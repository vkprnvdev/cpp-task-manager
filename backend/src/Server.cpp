#include "Server.h"
#include "Algorithms.h"
#include "Benchmark.h"
#include "Statistics.h"
#include <httplib.h>
#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>

Server::Server(TaskManager &tm, DependencyGraph &dg) : taskManager(tm), graph(dg)
{
}

static std::string nowStr()
{
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

void Server::start(int port)
{
    svr = std::make_unique<httplib::Server>();

    svr->set_logger([](const httplib::Request &req, const httplib::Response &res) {
        std::cout << "[" << nowStr() << "] " << req.method << " " << req.path << " -> " << res.status << std::endl;
    });

    svr->set_post_routing_handler([](const httplib::Request &, httplib::Response &res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
    });

    svr->Options(".*", [](const httplib::Request &, httplib::Response &res) { res.status = 204; });

    svr->Get("/api/health", [](const httplib::Request &, httplib::Response &res) {
        res.set_content(R"({"status":"ok"})", "application/json");
    });

    svr->Get("/api/tasks", [this](const httplib::Request &, httplib::Response &res) {
        nlohmann::json j = taskManager.getAllTasks();
        res.set_content(j.dump(), "application/json");
    });

    svr->Get("/api/benchmarks", [](const httplib::Request &, httplib::Response &res) {
        res.set_content(Benchmark::runAllBenchmarks().dump(), "application/json");
    });

    svr->Get("/api/stats", [this](const httplib::Request &, httplib::Response &res) {
        res.set_content(Statistics::calculateStats(taskManager.getAllTasks()).dump(), "application/json");
    });

    svr->Get("/api/tasks/recommended", [this](const httplib::Request &, httplib::Response &res) {
        auto order = graph.buildRecommendationOrder(taskManager.getAllTasks());
        res.set_content(nlohmann::json(order).dump(), "application/json");
    });

    svr->Post("/api/tasks/import", [this](const httplib::Request &req, httplib::Response &res) {
        try
        {
            auto json = nlohmann::json::parse(req.body);
            std::string format = json.value("format", "json");
            std::string content = json.value("content", "");

            std::string errorMsg;
            bool success = false;

            if (format == "csv")
            {
                success = taskManager.loadFromCSVString(content, errorMsg);
            }
            else if (format == "json")
            {
                success = taskManager.loadFromJSONString(content, errorMsg);
            }
            else
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Unknown format. Use 'csv' or 'json'"}}).dump(), "application/json");
                return;
            }

            if (success)
            {
                graph.clear();
                res.set_content(nlohmann::json({{"status", "ok"}, {"count", static_cast<int>(taskManager.getAllTasks().size())}}).dump(), "application/json");
            }
            else
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", errorMsg}}).dump(), "application/json");
            }
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    svr->Post("/api/tasks", [this](const httplib::Request &req, httplib::Response &res) {
        try
        {
            auto json = nlohmann::json::parse(req.body);
            Task task;
            task.name = json.value("name", "");
            task.priority = json.value("priority", 1);
            task.status = json.value("status", false);
            task.deadline = json.value("deadline", "");
            task.tags = json.value("tags", std::vector<std::string>{});

            std::string errorMsg;
            int assignedId = 0;
            if (taskManager.addTask(task, errorMsg, &assignedId))
            {
                task.id = assignedId;
                res.status = 201;
                res.set_content(nlohmann::json(task).dump(), "application/json");
            }
            else
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", errorMsg}}).dump(), "application/json");
            }
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    svr->Put("/api/tasks/(\\d+)", [this](const httplib::Request &req, httplib::Response &res) {
        try
        {
            int id = std::stoi(req.matches[1]);
            auto json = nlohmann::json::parse(req.body);
            Task updatedTask;
            updatedTask.id = id;
            updatedTask.name = json.value("name", "");
            updatedTask.priority = json.value("priority", 1);
            updatedTask.status = json.value("status", false);
            updatedTask.deadline = json.value("deadline", "");
            updatedTask.tags = json.value("tags", std::vector<std::string>{});

            std::string errorMsg;
            if (taskManager.updateTask(id, updatedTask, errorMsg))
            {
                const Task *saved = taskManager.getTaskById(id);
                if (saved)
                {
                    res.set_content(nlohmann::json(*saved).dump(), "application/json");
                }
                else
                {
                    res.status = 404;
                    res.set_content(nlohmann::json({{"error", "Task not found after update"}}).dump(), "application/json");
                }
            }
            else
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", errorMsg}}).dump(), "application/json");
            }
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    svr->Delete("/api/tasks/(\\d+)", [this](const httplib::Request &req, httplib::Response &res) {
        try
        {
            int id = std::stoi(req.matches[1]);
            if (taskManager.removeTaskById(id))
            {
                graph.removeTask(id);
                res.status = 204;
            }
            else
            {
                res.status = 404;
                res.set_content(nlohmann::json({{"error", "Task not found"}}).dump(), "application/json");
            }
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    std::cout << "Server started at http://localhost:" << port << std::endl;
    svr->listen("0.0.0.0", port);
}

void Server::stop()
{
    if (svr)
    {
        svr->stop();
    }
}