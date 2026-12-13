#include "DependencyGraph.h"
#include "Server.h"
#include "TaskManager.h"
#include <chrono>
#include <doctest/doctest.h>
#include <filesystem>
#include <fstream>
#include <httplib.h>
#include <thread>

namespace
{
void waitForServer(int port, int maxAttempts = 50)
{
    for (int i = 0; i < maxAttempts; ++i)
    {
        httplib::Client cli("127.0.0.1", port);
        cli.set_connection_timeout(0, 200000);
        cli.set_read_timeout(1, 0);
        auto res = cli.Get("/api/health");
        if (res && res->status == 200)
        {
            return;
        }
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

    httplib::Client cli("127.0.0.1", 18081);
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

    httplib::Client cli("127.0.0.1", 18082);

    // Create task
    auto createRes =
        cli.Post("/api/tasks", R"({"name":"Test Task","priority":7,"deadline":"2026-12-20","tags":["backend"]})",
                 "application/json");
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
    auto updateRes =
        cli.Put("/api/tasks/" + std::to_string(id),
                R"({"name":"Updated","priority":10,"deadline":"2026-12-25","status":true,"tags":["urgent"]})",
                "application/json");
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

    httplib::Client cli("127.0.0.1", 18083);

    nlohmann::json tasksArray = nlohmann::json::array({{{"id", 100},
                                                        {"name", "Imported"},
                                                        {"priority", 5},
                                                        {"status", false},
                                                        {"deadline", "2026-12-10"},
                                                        {"tags", nlohmann::json::array({"imported"})}}});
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

    httplib::Client cli("127.0.0.1", 18084);

    std::string csvContent =
        "id,name,priority,status,deadline,tags\n200,\"CSV Task\",9,false,2026-12-25,backend;urgent";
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

    httplib::Client cli("127.0.0.1", 18085);

    // Empty stats
    auto statsRes = cli.Get("/api/stats");
    CHECK(statsRes != nullptr);
    CHECK(statsRes->status == 200);
    auto stats = nlohmann::json::parse(statsRes->body);
    CHECK(stats["total"] == 0);

    // Add task and check stats
    cli.Post("/api/tasks", R"({"name":"Task 1","priority":5,"deadline":"2026-12-10"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Task 2","priority":8,"deadline":"2026-12-15","status":true})",
             "application/json");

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

    httplib::Client cli("127.0.0.1", 18086);

    // Add tasks
    cli.Post("/api/tasks", R"({"name":"Low priority","priority":1,"deadline":"2026-12-10"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"High priority","priority":10,"deadline":"2026-12-20"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Medium priority","priority":5,"deadline":"2026-12-15"})", "application/json");

    auto recRes = cli.Get("/api/recommendations");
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

TEST_CASE("Server: sorting endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18087); });
    waitForServer(18087);

    httplib::Client cli("127.0.0.1", 18087);

    // Add tasks with different priorities
    cli.Post("/api/tasks", R"({"name":"Task A","priority":3,"deadline":"2026-12-10"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Task B","priority":9,"deadline":"2026-12-15"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Task C","priority":5,"deadline":"2026-12-20"})", "application/json");

    // Test sorting by priority asc
    auto res = cli.Get("/api/tasks/sorted?method=quick&field=priority&direction=asc");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    auto tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 3);
    CHECK(tasks[0]["priority"] == 3);
    CHECK(tasks[1]["priority"] == 5);
    CHECK(tasks[2]["priority"] == 9);

    // Test sorting by priority desc
    res = cli.Get("/api/tasks/sorted?method=merge&field=priority&direction=desc");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks[0]["priority"] == 9);
    CHECK(tasks[1]["priority"] == 5);
    CHECK(tasks[2]["priority"] == 3);

    // Test insertion sort
    res = cli.Get("/api/tasks/sorted?method=insertion&field=priority&direction=asc");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks[0]["priority"] == 3);
    CHECK(tasks[1]["priority"] == 5);
    CHECK(tasks[2]["priority"] == 9);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: linear search endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18088); });
    waitForServer(18088);

    httplib::Client cli("127.0.0.1", 18088);

    cli.Post("/api/tasks", R"({"name":"Write report","priority":5,"deadline":"2026-12-10"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Fix bug","priority":8,"deadline":"2026-12-15"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Deploy server","priority":10,"deadline":"2026-12-20"})", "application/json");

    // Search by word
    auto res = cli.Get("/api/tasks/search?q=report");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    auto tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "Write report");

    // Search partial
    res = cli.Get("/api/tasks/search?q=server");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "Deploy server");

    // Empty query should return error
    res = cli.Get("/api/tasks/search?q=");
    CHECK(res != nullptr);
    CHECK(res->status == 400);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: binary search endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18089); });
    waitForServer(18089);

    httplib::Client cli("127.0.0.1", 18089);

    // Add tasks (server assigns IDs automatically)
    auto create1 =
        cli.Post("/api/tasks", R"({"name":"Task 10","priority":5,"deadline":"2026-12-10"})", "application/json");
    auto create2 =
        cli.Post("/api/tasks", R"({"name":"Task 20","priority":8,"deadline":"2026-12-15"})", "application/json");
    auto create3 =
        cli.Post("/api/tasks", R"({"name":"Task 30","priority":10,"deadline":"2026-12-20"})", "application/json");

    nlohmann::json t1 = nlohmann::json::parse(create1->body);
    nlohmann::json t2 = nlohmann::json::parse(create2->body);
    nlohmann::json t3 = nlohmann::json::parse(create3->body);
    int id1 = t1["id"];
    int id2 = t2["id"];
    int id3 = t3["id"];
    CHECK(id1 > 0);
    CHECK(id3 > 0);

    // Binary search existing ID
    auto res = cli.Get("/api/tasks/by-id?id=" + std::to_string(id2));
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    auto task = nlohmann::json::parse(res->body);
    CHECK(task["id"] == id2);
    CHECK(task["name"] == "Task 20");

    // Binary search non-existing ID
    res = cli.Get("/api/tasks/by-id?id=999");
    CHECK(res != nullptr);
    CHECK(res->status == 404);

    // Missing id parameter
    res = cli.Get("/api/tasks/by-id");
    CHECK(res != nullptr);
    CHECK(res->status == 400);

    // Non-numeric id parameter
    res = cli.Get("/api/tasks/by-id?id=abc");
    CHECK(res != nullptr);
    CHECK(res->status == 400);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: filter endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18090); });
    waitForServer(18090);

    httplib::Client cli("127.0.0.1", 18090);

    cli.Post("/api/tasks",
             R"({"name":"Task A","priority":9,"deadline":"2026-12-05","status":false,"tags":["backend"]})",
             "application/json");
    cli.Post("/api/tasks",
             R"({"name":"Task B","priority":3,"deadline":"2026-12-15","status":true,"tags":["frontend"]})",
             "application/json");
    cli.Post("/api/tasks",
             R"({"name":"Task C","priority":6,"deadline":"2026-12-25","status":false,"tags":["backend","tests"]})",
             "application/json");

    // Filter by status
    auto res = cli.Get("/api/tasks/filter?status=true");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    auto tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "Task B");

    // Filter by priority range
    res = cli.Get("/api/tasks/filter?minPriority=5&maxPriority=8");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "Task C");

    // Filter by deadline range
    res = cli.Get("/api/tasks/filter?deadlineFrom=2026-12-01&deadlineTo=2026-12-20");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 2);

    // Filter by tag
    res = cli.Get("/api/tasks/filter?tag=backend");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 2);

    // Combined filter
    res = cli.Get("/api/tasks/filter?status=false&minPriority=7&tag=backend");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "Task A");

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: top-n endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18091); });
    waitForServer(18091);

    httplib::Client cli("127.0.0.1", 18091);

    cli.Post("/api/tasks", R"({"name":"Low","priority":1,"deadline":"2026-12-10"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"High","priority":10,"deadline":"2026-12-20"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Medium","priority":5,"deadline":"2026-12-15"})", "application/json");
    cli.Post("/api/tasks", R"({"name":"Also High","priority":10,"deadline":"2026-12-05"})", "application/json");

    // Top-N by sort (default)
    auto res = cli.Get("/api/tasks/top-n?n=2");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    auto tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 2);
    CHECK(tasks[0]["priority"] == 10);
    CHECK(tasks[1]["priority"] == 10);

    // Top-N by BST
    res = cli.Get("/api/tasks/top-n?n=2&method=bst");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 2);
    CHECK(tasks[0]["priority"] == 10);
    CHECK(tasks[1]["priority"] == 10);

    // n larger than total
    res = cli.Get("/api/tasks/top-n?n=10");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 4);

    // Missing n parameter
    res = cli.Get("/api/tasks/top-n");
    CHECK(res != nullptr);
    CHECK(res->status == 400);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: export endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18092); });
    waitForServer(18092);

    httplib::Client cli("127.0.0.1", 18092);

    cli.Post("/api/tasks", R"({"name":"Export Test","priority":7,"deadline":"2026-12-10"})", "application/json");

    // Export JSON
    auto res = cli.Get("/api/tasks/export?format=json");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    auto tasks = nlohmann::json::parse(res->body);
    CHECK(tasks.size() == 1);
    CHECK(tasks[0]["name"] == "Export Test");

    // Export CSV
    res = cli.Get("/api/tasks/export?format=csv");
    CHECK(res != nullptr);
    CHECK(res->status == 200);
    std::string csv = res->body;
    CHECK(csv.find("Export Test") != std::string::npos);
    CHECK(csv.find("7") != std::string::npos);

    // Invalid format
    res = cli.Get("/api/tasks/export?format=xml");
    CHECK(res != nullptr);
    CHECK(res->status == 400);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: dependencies CRUD")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18093); });
    waitForServer(18093);

    httplib::Client cli("127.0.0.1", 18093);

    // Create tasks
    auto create1 =
        cli.Post("/api/tasks", R"({"name":"Task 1","priority":5,"deadline":"2026-12-10"})", "application/json");
    auto create2 =
        cli.Post("/api/tasks", R"({"name":"Task 2","priority":8,"deadline":"2026-12-15"})", "application/json");
    auto create3 =
        cli.Post("/api/tasks", R"({"name":"Task 3","priority":3,"deadline":"2026-12-20"})", "application/json");

    nlohmann::json t1 = nlohmann::json::parse(create1->body);
    nlohmann::json t2 = nlohmann::json::parse(create2->body);
    nlohmann::json t3 = nlohmann::json::parse(create3->body);
    int id1 = t1["id"];
    int id2 = t2["id"];
    int id3 = t3["id"];

    // Add dependency: task2 depends on task1
    nlohmann::json depBody = {{"taskId", id2}, {"dependsOnId", id1}};
    auto addRes = cli.Post("/api/dependencies", depBody.dump(), "application/json");
    CHECK(addRes != nullptr);
    CHECK(addRes->status == 200);

    // Get dependencies
    auto getRes = cli.Get("/api/dependencies");
    CHECK(getRes != nullptr);
    CHECK(getRes->status == 200);
    auto edges = nlohmann::json::parse(getRes->body);
    CHECK(edges.size() == 1);
    CHECK(edges[0]["taskId"] == id2);
    CHECK(edges[0]["dependsOnId"] == id1);

    // Add another dependency: task3 depends on task2
    depBody = {{"taskId", id3}, {"dependsOnId", id2}};
    addRes = cli.Post("/api/dependencies", depBody.dump(), "application/json");
    CHECK(addRes != nullptr);
    CHECK(addRes->status == 200);

    getRes = cli.Get("/api/dependencies");
    edges = nlohmann::json::parse(getRes->body);
    CHECK(edges.size() == 2);

    // Try to add duplicate dependency
    depBody = {{"taskId", id2}, {"dependsOnId", id1}};
    addRes = cli.Post("/api/dependencies", depBody.dump(), "application/json");
    CHECK(addRes != nullptr);
    CHECK(addRes->status == 400);

    // Try to add self-dependency
    depBody = {{"taskId", id1}, {"dependsOnId", id1}};
    addRes = cli.Post("/api/dependencies", depBody.dump(), "application/json");
    CHECK(addRes != nullptr);
    CHECK(addRes->status == 400);

    // Delete dependency
    auto delRes = cli.Delete("/api/dependencies?taskId=" + std::to_string(id3) + "&dependsOnId=" + std::to_string(id2));
    CHECK(delRes != nullptr);
    CHECK(delRes->status == 200);

    getRes = cli.Get("/api/dependencies");
    edges = nlohmann::json::parse(getRes->body);
    CHECK(edges.size() == 1);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: cycle detection and rollback")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18094); });
    waitForServer(18094);

    httplib::Client cli("127.0.0.1", 18094);

    // Create tasks
    auto create1 =
        cli.Post("/api/tasks", R"({"name":"Task 1","priority":5,"deadline":"2026-12-10"})", "application/json");
    auto create2 =
        cli.Post("/api/tasks", R"({"name":"Task 2","priority":8,"deadline":"2026-12-15"})", "application/json");
    auto create3 =
        cli.Post("/api/tasks", R"({"name":"Task 3","priority":3,"deadline":"2026-12-20"})", "application/json");

    nlohmann::json t1 = nlohmann::json::parse(create1->body);
    nlohmann::json t2 = nlohmann::json::parse(create2->body);
    nlohmann::json t3 = nlohmann::json::parse(create3->body);
    int id1 = t1["id"];
    int id2 = t2["id"];
    int id3 = t3["id"];

    // Add dependency: task2 depends on task1
    nlohmann::json depBody = {{"taskId", id2}, {"dependsOnId", id1}};
    auto addRes = cli.Post("/api/dependencies", depBody.dump(), "application/json");
    CHECK(addRes != nullptr);
    CHECK(addRes->status == 200);

    // Add dependency: task3 depends on task2
    depBody = {{"taskId", id3}, {"dependsOnId", id2}};
    addRes = cli.Post("/api/dependencies", depBody.dump(), "application/json");
    CHECK(addRes != nullptr);
    CHECK(addRes->status == 200);

    // Try to create cycle: task1 depends on task3 (would create 1->2->3->1)
    depBody = {{"taskId", id1}, {"dependsOnId", id3}};
    addRes = cli.Post("/api/dependencies", depBody.dump(), "application/json");
    CHECK(addRes != nullptr);
    CHECK(addRes->status == 400);
    auto err = nlohmann::json::parse(addRes->body);
    CHECK(err["error"] == "Cannot add dependency: cycle detected");

    // Verify cycle edge was NOT added (graph should still have only 2 edges)
    auto getRes = cli.Get("/api/dependencies");
    auto edges = nlohmann::json::parse(getRes->body);
    CHECK(edges.size() == 2);

    // Recommendations should still work
    auto recRes = cli.Get("/api/recommendations");
    CHECK(recRes != nullptr);
    CHECK(recRes->status == 200);
    auto order = nlohmann::json::parse(recRes->body);
    CHECK(order.size() == 3);
    CHECK(order[0]["id"] == id1); // task1 first (no deps)
    CHECK(order[1]["id"] == id2); // task2 depends on task1
    CHECK(order[2]["id"] == id3); // task3 depends on task2

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: задачу нельзя выполнить раньше её предпосылок")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18099); });
    waitForServer(18099);
    httplib::Client cli("127.0.0.1", 18099);

    // 1 «Купить колёса», 2 «Собрать машину»: 2 зависит от 1
    REQUIRE(cli.Post("/api/tasks", R"({"name":"Купить колёса","priority":5,"deadline":"2026-12-20"})",
                     "application/json"));
    REQUIRE(cli.Post("/api/tasks", R"({"name":"Собрать машину","priority":8,"deadline":"2026-12-25"})",
                     "application/json"));
    REQUIRE(cli.Post("/api/dependencies", R"({"taskId":2,"dependsOnId":1})", "application/json"));

    const std::string carDone = R"({"name":"Собрать машину","priority":8,"status":true,"deadline":"2026-12-25"})";
    const std::string wheelsDone = R"({"name":"Купить колёса","priority":5,"status":true,"deadline":"2026-12-20"})";
    const std::string wheelsOpen = R"({"name":"Купить колёса","priority":5,"status":false,"deadline":"2026-12-20"})";

    auto early = cli.Put("/api/tasks/2", carDone, "application/json");
    REQUIRE(early);
    CHECK(early->status == 400);
    CHECK(early->body.find("#1") != std::string::npos);
    CHECK_FALSE(tm.getTaskById(2)->status);

    auto wheels = cli.Put("/api/tasks/1", wheelsDone, "application/json");
    REQUIRE(wheels);
    CHECK(wheels->status == 200);
    auto car = cli.Put("/api/tasks/2", carDone, "application/json");
    REQUIRE(car);
    CHECK(car->status == 200);

    // Обратный случай: снять отметку с предпосылки, когда зависимая уже выполнена
    auto reopen = cli.Put("/api/tasks/1", wheelsOpen, "application/json");
    REQUIRE(reopen);
    CHECK(reopen->status == 400);
    CHECK(reopen->body.find("#2") != std::string::npos);
    CHECK(tm.getTaskById(1)->status);

    // Правка выполненной задачи без смены статуса не блокируется
    auto rename = cli.Put("/api/tasks/2",
                          R"({"name":"Собрать машину целиком","priority":8,"status":true,"deadline":"2026-12-25"})",
                          "application/json");
    REQUIRE(rename);
    CHECK(rename->status == 200);

    // Новая связь не может сделать выполненную задачу зависимой от невыполненной
    REQUIRE(cli.Post("/api/tasks", R"({"name":"Поставить на учёт","priority":3,"deadline":"2026-12-28"})",
                     "application/json"));
    auto link = cli.Post("/api/dependencies", R"({"taskId":2,"dependsOnId":3})", "application/json");
    REQUIRE(link);
    CHECK(link->status == 400);
    auto links = cli.Get("/api/dependencies");
    REQUIRE(links);
    CHECK(nlohmann::json::parse(links->body).size() == 1);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: ответ на создание задачи совпадает с сохранённой задачей")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18100); });
    waitForServer(18100);
    httplib::Client cli("127.0.0.1", 18100);

    auto created = cli.Post("/api/tasks",
                            R"({"name":"  Купить колёса  ","priority":5,"deadline":"2026-12-20","tags":["car"," ",""]})",
                            "application/json");
    REQUIRE(created);
    CHECK(created->status == 201);
    const nlohmann::json body = nlohmann::json::parse(created->body);
    CHECK(body["name"] == "Купить колёса");
    CHECK(body["tags"] == nlohmann::json::array({"car"}));
    CHECK(body["name"] == tm.getTaskById(body["id"].get<int>())->name);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: benchmarks endpoint")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18095); });
    waitForServer(18095);

    httplib::Client cli("127.0.0.1", 18095);
    cli.set_connection_timeout(30, 0);
    // InsertionSort on 50 000 tasks takes about a minute in a Debug build (CI)
    cli.set_read_timeout(300, 0);

    auto res = cli.Get("/api/benchmarks");
    CHECK(res != nullptr);
    CHECK(res->status == 200);

    auto data = nlohmann::json::parse(res->body);
    CHECK(data.contains("meta"));
    CHECK(data.contains("sizes"));
    CHECK(data.contains("results"));
    CHECK(data.contains("complexity"));

    CHECK(data["meta"]["unit"] == "us");
    CHECK(data["meta"]["topN"] == 10);
    CHECK(data["meta"]["seed"] == 42);
    CHECK(data["meta"]["sortField"] == "priority");
    CHECK(data["meta"]["searchIterations"]["linear"] == 5);
    CHECK(data["meta"]["searchIterations"]["binary"] == 1000);

    CHECK(data["sizes"].size() == 6);
    CHECK(data["results"].size() == 6);

    for (const auto &result : data["results"])
    {
        CHECK(result.contains("size"));
        CHECK(result.contains("sorting"));
        CHECK(result.contains("searching"));
        CHECK(result.contains("topN"));

        CHECK(result["sorting"].contains("quickSort"));
        CHECK(result["sorting"].contains("mergeSort"));
        CHECK(result["sorting"].contains("insertionSort"));
        CHECK(result["searching"].contains("linearSearch"));
        CHECK(result["searching"].contains("binarySearch"));
        CHECK(result["topN"].contains("bySort"));
        CHECK(result["topN"].contains("byBST"));
    }

    for (const auto &result : data["results"])
    {
        CHECK(result["sorting"]["insertionSort"].is_number());
    }

    server.stop();
    serverThread.join();
}

TEST_CASE("Server: strict query parameter validation returns 400")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    std::thread serverThread([&server]() { server.start(18096); });
    waitForServer(18096);

    httplib::Client cli("127.0.0.1", 18096);

    cli.Post("/api/tasks", R"({"name":"Task 1","priority":5,"deadline":"2026-12-10"})", "application/json");

    // /api/tasks/sorted invalid enum params
    auto res = cli.Get("/api/tasks/sorted?method=bubble");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    res = cli.Get("/api/tasks/sorted?field=unknown");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    res = cli.Get("/api/tasks/sorted?direction=sideways");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    // /api/tasks/top-n invalid method and trailing-junk int
    res = cli.Get("/api/tasks/top-n?n=5&method=magic");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    res = cli.Get("/api/tasks/top-n?n=10abc");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    // /api/tasks/by-id trailing-junk int
    res = cli.Get("/api/tasks/by-id?id=10abc");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    // /api/tasks/filter invalid status and trailing-junk priority ints
    res = cli.Get("/api/tasks/filter?status=invalid");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    res = cli.Get("/api/tasks/filter?minPriority=10abc");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    res = cli.Get("/api/tasks/filter?maxPriority=10abc");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    // DELETE /api/dependencies trailing-junk ints
    res = cli.Delete("/api/dependencies?taskId=10abc&dependsOnId=1");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    res = cli.Delete("/api/dependencies?taskId=1&dependsOnId=2xyz");
    REQUIRE(res != nullptr);
    CHECK(res->status == 400);

    server.stop();
    serverThread.join();
}

// ==================== Saving data to files ====================

namespace
{
std::filesystem::path freshDataDir(const std::string &name)
{
    const std::filesystem::path dir = std::filesystem::temp_directory_path() / ("task_manager_test_" + name);
    std::filesystem::remove_all(dir);
    return dir;
}

void writeText(const std::filesystem::path &path, const std::string &content)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << content;
}

nlohmann::json readJson(const std::filesystem::path &path)
{
    std::ifstream file(path);
    return nlohmann::json::parse(file);
}
} // namespace

TEST_CASE("Server: задачи и связи сохраняются в файлы и загружаются обратно")
{
    const std::filesystem::path dir = freshDataDir("roundtrip");
    std::string errorMsg;
    {
        TaskManager tm;
        DependencyGraph dg;
        Task wheels;
        wheels.name = "Купить колёса";
        wheels.priority = 5;
        wheels.deadline = "2026-12-20";
        wheels.tags = {"car"};
        Task car;
        car.name = "Собрать машину";
        car.priority = 8;
        car.deadline = "2026-12-25";
        REQUIRE(tm.addTask(wheels, errorMsg));
        REQUIRE(tm.addTask(car, errorMsg));
        REQUIRE(dg.addDependency(2, 1));

        Server server(tm, dg, dir.string());
        REQUIRE(server.saveData(errorMsg));
    }

    CHECK(std::filesystem::exists(dir / "tasks.json"));
    CHECK(std::filesystem::exists(dir / "dependencies.json"));

    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg, dir.string());
    REQUIRE(server.loadData(errorMsg));

    REQUIRE(tm.getAllTasks().size() == 2);
    REQUIRE(tm.getTaskById(1) != nullptr);
    CHECK(tm.getTaskById(1)->name == "Купить колёса");
    CHECK(tm.getTaskById(1)->tags == std::vector<std::string>{"car"});
    CHECK(tm.getTaskById(2)->name == "Собрать машину");

    const auto &adj = dg.getAdjacencyList();
    REQUIRE(adj.count(1) == 1);
    CHECK(adj.at(1) == std::vector<int>{2});

    std::filesystem::remove_all(dir);
}

TEST_CASE("Server: изменения через API сразу записываются на диск")
{
    const std::filesystem::path dir = freshDataDir("api");
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg, dir.string());

    std::thread serverThread([&server]() { server.start(18097); });
    waitForServer(18097);
    httplib::Client cli("127.0.0.1", 18097);

    auto first = cli.Post("/api/tasks", R"({"name":"Купить колёса","priority":5,"deadline":"2026-12-20"})",
                          "application/json");
    auto second = cli.Post("/api/tasks", R"({"name":"Собрать машину","priority":8,"deadline":"2026-12-25"})",
                           "application/json");
    REQUIRE(first);
    REQUIRE(second);
    CHECK(first->status == 201);
    CHECK(second->status == 201);
    CHECK(readJson(dir / "tasks.json").size() == 2);

    auto dep = cli.Post("/api/dependencies", R"({"taskId":2,"dependsOnId":1})", "application/json");
    REQUIRE(dep);
    CHECK(dep->status == 200);
    const nlohmann::json edges = readJson(dir / "dependencies.json");
    REQUIRE(edges.size() == 1);
    CHECK(edges[0]["taskId"] == 2);
    CHECK(edges[0]["dependsOnId"] == 1);

    auto removed = cli.Delete("/api/tasks/1");
    REQUIRE(removed);
    CHECK(removed->status == 204);
    CHECK(readJson(dir / "tasks.json").size() == 1);
    CHECK(readJson(dir / "dependencies.json").empty());

    server.stop();
    serverThread.join();
    std::filesystem::remove_all(dir);
}

TEST_CASE("Server: правка, удаление связи и импорт тоже записываются на диск")
{
    const std::filesystem::path dir = freshDataDir("api_more");
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg, dir.string());

    std::thread serverThread([&server]() { server.start(18098); });
    waitForServer(18098);
    httplib::Client cli("127.0.0.1", 18098);

    REQUIRE(cli.Post("/api/tasks", R"({"name":"Купить колёса","priority":5,"deadline":"2026-12-20"})",
                     "application/json"));
    REQUIRE(cli.Post("/api/tasks", R"({"name":"Собрать машину","priority":8,"deadline":"2026-12-25"})",
                     "application/json"));
    REQUIRE(cli.Post("/api/dependencies", R"({"taskId":2,"dependsOnId":1})", "application/json"));

    auto updated = cli.Put("/api/tasks/1",
                           R"({"name":"Купить колёса","priority":5,"status":true,"deadline":"2026-12-20"})",
                           "application/json");
    REQUIRE(updated);
    CHECK(updated->status == 200);
    const nlohmann::json afterPut = readJson(dir / "tasks.json");
    REQUIRE(afterPut.size() == 2);
    CHECK(afterPut[0]["status"] == true);

    auto unlinked = cli.Delete("/api/dependencies?taskId=2&dependsOnId=1");
    REQUIRE(unlinked);
    CHECK(unlinked->status == 200);
    CHECK(readJson(dir / "dependencies.json").empty());

    // Import replaces the list and clears links, and the files must say the same
    REQUIRE(cli.Post("/api/dependencies", R"({"taskId":2,"dependsOnId":1})", "application/json"));
    const nlohmann::json importBody = {
        {"format", "json"},
        {"content", R"([{"id":10,"name":"Новая","priority":3,"status":false,"deadline":"2026-12-30","tags":[]}])"}};
    auto imported = cli.Post("/api/tasks/import", importBody.dump(), "application/json");
    REQUIRE(imported);
    CHECK(imported->status == 200);
    const nlohmann::json afterImport = readJson(dir / "tasks.json");
    REQUIRE(afterImport.size() == 1);
    CHECK(afterImport[0]["id"] == 10);
    CHECK(readJson(dir / "dependencies.json").empty());

    server.stop();
    serverThread.join();
    std::filesystem::remove_all(dir);
}

TEST_CASE("Server: испорченный файл задач не загружается")
{
    const std::filesystem::path dir = freshDataDir("broken");
    writeText(dir / "tasks.json", "{ not json");

    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg, dir.string());
    std::string errorMsg;
    CHECK_FALSE(server.loadData(errorMsg));
    CHECK(errorMsg.find("tasks.json") != std::string::npos);

    std::filesystem::remove_all(dir);
}

TEST_CASE("Server: связь с несуществующей задачей пропускается при загрузке")
{
    const std::filesystem::path dir = freshDataDir("missing_task");
    writeText(dir / "tasks.json",
              R"([{"id":1,"name":"Купить колёса","priority":5,"status":false,"deadline":"2026-12-20","tags":[]}])");
    writeText(dir / "dependencies.json", R"([{"taskId":1,"dependsOnId":99}])");

    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg, dir.string());
    std::string errorMsg;
    REQUIRE(server.loadData(errorMsg));
    CHECK(tm.getAllTasks().size() == 1);
    CHECK(dg.getAdjacencyList().empty());

    std::filesystem::remove_all(dir);
}

TEST_CASE("Server: связь из файла, замыкающая цикл, пропускается при загрузке")
{
    const std::filesystem::path dir = freshDataDir("cycle");
    writeText(dir / "tasks.json",
              R"([{"id":1,"name":"Купить колёса","priority":5,"status":false,"deadline":"2026-12-20","tags":[]},)"
              R"({"id":2,"name":"Собрать машину","priority":8,"status":false,"deadline":"2026-12-25","tags":[]}])");
    writeText(dir / "dependencies.json", R"([{"taskId":2,"dependsOnId":1},{"taskId":1,"dependsOnId":2}])");

    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg, dir.string());
    std::string errorMsg;
    REQUIRE(server.loadData(errorMsg));
    CHECK(tm.getAllTasks().size() == 2);
    CHECK_FALSE(dg.hasCycleDFS());
    const auto &adj = dg.getAdjacencyList();
    REQUIRE(adj.count(1) == 1);
    CHECK(adj.at(1) == std::vector<int>{2});
    CHECK((adj.count(2) == 0 || adj.at(2).empty()));

    std::filesystem::remove_all(dir);
}

TEST_CASE("Server: без папки данных ничего не сохраняется и не загружается")
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);
    std::string errorMsg;
    CHECK(server.loadData(errorMsg));
    CHECK(server.saveData(errorMsg));
    CHECK(tm.getAllTasks().empty());
}
