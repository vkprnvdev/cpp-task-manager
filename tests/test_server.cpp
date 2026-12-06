#include "Server.h"
#include "TaskManager.h"
#include "DependencyGraph.h"
#include <httplib.h>
#include <doctest/doctest.h>
#include <thread>
#include <chrono>

namespace
{
Task makeTask(int id, const std::string &name, int priority, const std::string &deadline, bool status = false,
              const std::vector<std::string> &tags = {})
{
    Task t;
    t.id = id;
    t.name = name;
    t.priority = priority;
    t.status = status;
    t.deadline = deadline;
    t.tags = tags;
    return t;
}

void waitForServer(int port, int maxAttempts = 50)
{
    for (int i = 0; i < maxAttempts; ++i)
    {
        httplib::Client cli("localhost", port);
        auto res = cli.Get("/api/health");
        if (res && res->status == 200)
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
} // namespace

TEST_CASE("Server: health endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18081); });
    waitForServer(18081);

    httplib::Client cli("localhost", 18081);
    auto res = cli.Get("/api/health");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    CHECK(res->body == R"({"status":"ok"})");

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: CRUD operations")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18082); });
    waitForServer(18082);

    httplib::Client cli("localhost", 18082);

    // Create task
    auto createRes = cli.Post("/api/tasks", R"({"name":"Test Task","priority":7,"deadline":"2026-12-20","tags":["backend"]})", "application/json");
    CHECK(createRes != nullptr);
    CHECK(createRes->status == 201);
    nlohmann::json created = nlohmann::json::parse(createRes->body);
    int id = created["id"];
    CHECK(id > 0);
    CHECK(created["name"] == "Test Task");
    CHECK(created["priority"] == 7);

    // List tasks
    auto listRes = cli.Get("/api/tasks");
    CHECK(listRes != nullptr);
    CHECK(listRes->status == 200);
    auto tasks = nlohmann::json::parse(listRes->body);
    CHECK(tasks.size() == 1);

    // Update task
    auto updateRes = cli.Put("/api/tasks/" + std::to_string(id), R"({"name":"Updated","priority":10,"deadline":"2026-12-25","status":true,"tags":["urgent"]})", "application/json");
    CHECK(updateRes != nullptr);
    CHECK(updateRes->status == 200);
    auto updated = nlohmann::json::parse(updateRes->body);
    CHECK(updated["name"] == "Updated");
    CHECK(updated["priority"] == 10);
    CHECK(updated["status"] == true);

    // Delete task
    auto deleteRes = cli.Delete("/api/tasks/" + std::to_string(id));
    CHECK(deleteRes != nullptr);
    CHECK(deleteRes->status == 204);

    // Verify deleted
    auto listRes2 = cli.Get("/api/tasks");
    auto tasks2 = nlohmann::json::parse(listRes2->body);
    CHECK(tasks2.empty());

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: import JSON")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18083); });
    waitForServer(18083);

    httplib::Client cli("localhost", 18083);

    nlohmann::json tasksArray = nlohmann::json::array({
        {{"id", 100}, {"name", "Imported"}, {"priority", 5}, {"status", false}, {"deadline", "2026-12-10"}, {"tags", nlohmann::json::array({"imported"})}}
    });
    nlohmann::json requestBody = {{"format", "json"}, {"content", tasksArray.dump()}};
    std::string body = requestBody.dump();

    auto importRes = cli.Post("/api/tasks/import", body, "application/json");
    CHECK(importRes != nullptr);
    CHECK(importRes->status == 200);
    auto result = nlohmann::json::parse(importRes->body);
    CHECK(result["status"] == "ok");
    CHECK(result["count"] == 1);

    auto listRes = cli.Get("/api/tasks");
    auto tasks = nlohmann::json::parse(listRes->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "Imported");

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: import CSV")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18084); });
    waitForServer(18084);

    httplib::Client cli("localhost", 18084);

    std::string csvContent = "id,name,priority,status,deadline,tags\n200,\"CSV Task\",9,false,2026-12-25,backend;urgent";
    nlohmann::json requestBody = {{"format", "csv"}, {"content", csvContent}};
    std::string body = requestBody.dump();

    auto importRes = cli.Post("/api/tasks/import", body, "application/json");
    CHECK(importRes != nullptr);
    CHECK(importRes->status == 200);
    auto result = nlohmann::json::parse(importRes->body);
    CHECK(result["status"] == "ok");
    CHECK(result["count"] == 1);

    auto listRes = cli.Get("/api/tasks");
    auto tasks = nlohmann::json::parse(listRes->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "CSV Task");
    CHECK(tasks[0]["tags"].size() == 2);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: stats endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18085); });
    waitForServer(18085);

    httplib::Client cli("localhost", 18085);

    // Empty stats
    auto statsRes = cli.Get("/api/stats");
    CHECK(statsRes != nullptr);
    CHECK(statsRes->status == 200);
    auto stats = nlohmann::json::parse(statsRes->body);
    CHECK(stats["total"] == 0);

    // Add task and check stats
    cli.Post("/api/tasks", R"({"name":"Task 1","priority":5,"deadline":"2026-12-10"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Task 2","priority":8,"deadline":"2026-12-15","status":true})", "application/json");

    auto statsRes2 = cli.Get("/api/stats");
    auto stats2 = nlohmann::json::parse(statsRes2->body);
    CHECK(stats2["total"] == 2);
    CHECK(stats2["completed"] == 1);
    CHECK(stats2["pending"] == 1);
    CHECK(stats2["byPriority"]["5"] == 1);
    CHECK(stats2["byPriority"]["8"] == 1);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: recommended order")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18086); });
    waitForServer(18086);

    httplib::Client cli("localhost", 18086);

    // Add tasks
    cli.Post("/api/tasks", R"({"name":"Low priority","priority":1,"deadline":"2026-12-10"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"High priority","priority":10,"deadline":"2026-12-20"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Medium priority","priority":5,"deadline":"2026-12-15"})", "application/json");

    auto recRes = cli.Get("/api/tasks/recommended");
    CHECK(recRes != nullptr);
    CHECK(recRes->status == 200);
    auto order = nlohmann::json::parse(recRes->body);
    CHECK(order.size() == 3);
    // Should be sorted by priority descending
    CHECK(order[0]["priority"] == 10);
    CHECK(order[1]["priority"] == 5);
    CHECK(order[2]["priority"] == 1);

    server.stop();
    serverThread.join();
}