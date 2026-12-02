#include "Server.h"
#include "Algorithms.h"
#include "Benchmark.h"
#include "Statistics.h"
#include <httplib.h>
#include <iostream>

Server::Server(TaskManager &tm, DependencyGraph &dg) : taskManager(tm), graph(dg)
{
}

void Server::start(int port)
{
    httplib::Server svr;

    svr.set_post_routing_handler([](const httplib::Request &, httplib::Response &res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, PATCH, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
    });

    svr.Options(".*", [](const httplib::Request &, httplib::Response &res) { res.status = 204; });

    svr.Get("/api/health", [](const httplib::Request &, httplib::Response &res) {
        res.set_content(R"({"status":"ok"})", "application/json");
    });

    svr.Get("/api/tasks", [this](const httplib::Request &, httplib::Response &res) {
        nlohmann::json j = taskManager.getAllTasks();
        res.set_content(j.dump(), "application/json");
    });

    svr.Get("/api/benchmarks", [](const httplib::Request &, httplib::Response &res) {
        res.set_content(Benchmark::runAllBenchmarks().dump(), "application/json");
    });

    std::cout << "Server started at http://localhost:" << port << std::endl;
    svr.listen("0.0.0.0", port);
}