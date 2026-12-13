#include "Server.h"
#include "Algorithms.h"
#include "Benchmark.h"
#include "Statistics.h"
#include <cctype>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <httplib.h>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace
{
std::mutex logMutex;

// The adjacency list stores prerequisite -> dependent tasks; outside the server an edge is {taskId, dependsOnId}
nlohmann::json edgesToJson(const DependencyGraph &graph)
{
    nlohmann::json edges = nlohmann::json::array();
    for (const auto &entry : graph.getAdjacencyList())
    {
        for (int dependent : entry.second)
        {
            edges.push_back({{"taskId", dependent}, {"dependsOnId", entry.first}});
        }
    }
    return edges;
}

// Write next to the target and then rename: a crash in the middle of writing leaves the old file intact
bool writeFileAtomically(const std::filesystem::path &path, const std::string &content, std::string &errorMsg)
{
    const std::filesystem::path tmpPath = path.string() + ".tmp";
    {
        std::ofstream file(tmpPath);
        if (!file.is_open())
        {
            errorMsg = "Cannot open file for writing: " + tmpPath.string();
            return false;
        }
        file << content << '\n';
        if (!file.good())
        {
            errorMsg = "Failed while writing file: " + tmpPath.string();
            return false;
        }
    }

    std::error_code ec;
    std::filesystem::rename(tmpPath, path, ec);
    if (ec)
    {
        errorMsg = "Cannot replace " + path.string() + ": " + ec.message();
        return false;
    }
    return true;
}

bool parseIntStrict(const std::string &raw, int &outValue)
{
    if (raw.empty())
    {
        return false;
    }

    for (std::size_t i = 0; i < raw.size(); ++i)
    {
        if (std::isspace(static_cast<unsigned char>(raw[i])))
        {
            return false;
        }
    }

    try
    {
        std::size_t pos = 0;
        int val = std::stoi(raw, &pos);
        if (pos != raw.size())
        {
            return false;
        }
        outValue = val;
        return true;
    }
    catch (const std::exception &)
    {
        return false;
    }
}
// ТЗ: если A зависит от B, B выполняется раньше A. Проверка на сервере, а не только в интерфейсе,
// чтобы порядок нельзя было нарушить запросом в обход страницы.
// Возвращает текст ошибки или пустую строку, если смена статуса допустима.
std::string findStatusConflict(const TaskManager &taskManager, const DependencyGraph &graph, int id, bool wasDone,
                               bool willBeDone)
{
    const auto &adjList = graph.getAdjacencyList();
    std::string blocking;

    if (!wasDone && willBeDone)
    {
        // Предпосылки id: вершины, в списке смежности которых есть id
        for (const auto &edges : adjList)
        {
            for (std::size_t k = 0; k < edges.second.size(); ++k)
            {
                const Task *prerequisite = taskManager.getTaskById(edges.first);
                if (edges.second[k] == id && prerequisite && !prerequisite->status)
                {
                    blocking += (blocking.empty() ? "#" : ", #") + std::to_string(edges.first);
                }
            }
        }
        return blocking.empty() ? "" : "Cannot complete task: complete these tasks first: " + blocking;
    }

    if (wasDone && !willBeDone)
    {
        const auto dependents = adjList.find(id);
        if (dependents == adjList.end())
        {
            return "";
        }
        for (std::size_t k = 0; k < dependents->second.size(); ++k)
        {
            const Task *dependent = taskManager.getTaskById(dependents->second[k]);
            if (dependent && dependent->status)
            {
                blocking += (blocking.empty() ? "#" : ", #") + std::to_string(dependent->id);
            }
        }
        return blocking.empty() ? "" : "Cannot reopen task: these completed tasks depend on it: " + blocking;
    }

    return "";
}

} // namespace

Server::Server(TaskManager &tm, DependencyGraph &dg, std::string dataDir)
    : taskManager(tm), graph(dg), dataDir_(std::move(dataDir))
{
}

bool Server::saveData(std::string &errorMsg) const
{
    if (dataDir_.empty())
    {
        return true;
    }

    const std::filesystem::path dir(dataDir_);
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec)
    {
        errorMsg = "Cannot create data directory " + dir.string() + ": " + ec.message();
        return false;
    }

    return writeFileAtomically(dir / "tasks.json", taskManager.exportToJSONString(2), errorMsg) &&
           writeFileAtomically(dir / "dependencies.json", edgesToJson(graph).dump(2), errorMsg);
}

bool Server::loadData(std::string &errorMsg)
{
    if (dataDir_.empty())
    {
        return true;
    }

    const std::filesystem::path tasksPath = std::filesystem::path(dataDir_) / "tasks.json";
    const std::filesystem::path depsPath = std::filesystem::path(dataDir_) / "dependencies.json";

    // No files yet is a normal first start
    if (std::filesystem::exists(tasksPath) && !taskManager.loadFromJSON(tasksPath.string(), errorMsg))
    {
        errorMsg = tasksPath.string() + ": " + errorMsg;
        return false;
    }

    if (!std::filesystem::exists(depsPath))
    {
        return true;
    }

    std::ifstream file(depsPath);
    nlohmann::json edges;
    try
    {
        file >> edges;
    }
    catch (const nlohmann::json::exception &e)
    {
        errorMsg = depsPath.string() + ": invalid JSON: " + e.what();
        return false;
    }
    if (!edges.is_array())
    {
        errorMsg = depsPath.string() + ": root must be an array of {taskId, dependsOnId}";
        return false;
    }

    for (const auto &edge : edges)
    {
        if (!edge.is_object() || !edge.contains("taskId") || !edge.contains("dependsOnId") ||
            !edge["taskId"].is_number_integer() || !edge["dependsOnId"].is_number_integer())
        {
            errorMsg = depsPath.string() + ": every item must be {taskId, dependsOnId} with integer IDs";
            return false;
        }

        const int taskId = edge["taskId"].get<int>();
        const int dependsOnId = edge["dependsOnId"].get<int>();

        // A broken link should not cost the user all of their tasks, so it is skipped with a warning
        if (!taskManager.getTaskById(taskId) || !taskManager.getTaskById(dependsOnId) ||
            !graph.addDependency(taskId, dependsOnId))
        {
            std::cerr << "Skipped dependency " << dependsOnId << " -> " << taskId << " from " << depsPath.string()
                      << std::endl;
            continue;
        }
        if (graph.hasCycleDFS())
        {
            graph.removeDependency(taskId, dependsOnId);
            std::cerr << "Skipped dependency " << dependsOnId << " -> " << taskId << ": it creates a cycle"
                      << std::endl;
        }
    }

    errorMsg.clear();
    return true;
}

void Server::persist(httplib::Response &res) const
{
    std::string errorMsg;
    if (!saveData(errorMsg))
    {
        std::cerr << "Failed to save data: " << errorMsg << std::endl;
        res.status = 500;
        res.set_content(nlohmann::json({{"error", "Change applied but not saved to disk: " + errorMsg}}).dump(),
                        "application/json");
    }
}

static std::string nowStr()
{
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

#ifdef _WIN32
    std::tm tm_buf;
    localtime_s(&tm_buf, &in_time_t);
#else
    std::tm tm_buf;
    localtime_r(&in_time_t, &tm_buf);
#endif

    std::stringstream ss;
    ss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

static void sortTasksById(std::vector<Task> &arr)
{
    for (std::size_t i = 1; i < arr.size(); ++i)
    {
        Task key = std::move(arr[i]);
        std::size_t j = i;
        while (j > 0 && key.id < arr[j - 1].id)
        {
            arr[j] = std::move(arr[j - 1]);
            --j;
        }
        arr[j] = std::move(key);
    }
}

void Server::start(int port)
{
    svr = std::make_unique<httplib::Server>();

    svr->set_logger([](const httplib::Request &req, const httplib::Response &res) {
        std::lock_guard<std::mutex> logLock(logMutex);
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

    // ==================== Tasks CRUD ====================
    svr->Get("/api/tasks", [this](const httplib::Request &, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        nlohmann::json j = taskManager.getAllTasks();
        res.set_content(j.dump(), "application/json");
    });

    svr->Post("/api/tasks", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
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
                // Answer with the stored task: addTask trims the name and drops empty tags,
                // so the request body is not what was saved
                task = *taskManager.getTaskById(assignedId);
                res.status = 201;
                res.set_content(nlohmann::json(task).dump(), "application/json");
                persist(res);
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
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            int id = std::stoi(req.matches[1]);
            const Task *current = taskManager.getTaskById(id);
            if (!current)
            {
                res.status = 404;
                res.set_content(nlohmann::json({{"error", "Task not found"}}).dump(), "application/json");
                return;
            }

            auto json = nlohmann::json::parse(req.body);
            Task updatedTask;
            updatedTask.id = id;
            updatedTask.name = json.value("name", "");
            updatedTask.priority = json.value("priority", 1);
            updatedTask.status = json.value("status", false);
            updatedTask.deadline = json.value("deadline", "");
            updatedTask.tags = json.value("tags", std::vector<std::string>{});

            const std::string conflict = findStatusConflict(taskManager, graph, id, current->status, updatedTask.status);
            if (!conflict.empty())
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", conflict}}).dump(), "application/json");
                return;
            }

            std::string errorMsg;
            if (taskManager.updateTask(id, updatedTask, errorMsg))
            {
                const Task *saved = taskManager.getTaskById(id);
                if (saved)
                {
                    res.set_content(nlohmann::json(*saved).dump(), "application/json");
                    persist(res);
                }
                else
                {
                    res.status = 404;
                    res.set_content(nlohmann::json({{"error", "Task not found after update"}}).dump(),
                                    "application/json");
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
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            int id = std::stoi(req.matches[1]);
            if (taskManager.removeTaskById(id))
            {
                graph.removeTask(id);
                res.status = 204;
                persist(res);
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

    // ==================== Import / Export ====================
    svr->Post("/api/tasks/import", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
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
                res.set_content(nlohmann::json({{"error", "Unknown format. Use 'csv' or 'json'"}}).dump(),
                                "application/json");
                return;
            }

            if (success)
            {
                graph.clear();
                res.set_content(
                    nlohmann::json({{"status", "ok"}, {"count", static_cast<int>(taskManager.getAllTasks().size())}})
                        .dump(),
                    "application/json");
                persist(res);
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

    svr->Get("/api/tasks/export", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::string format = req.get_param_value("format");
        if (format != "csv" && format != "json")
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", "Unknown format. Use 'csv' or 'json'"}}).dump(),
                            "application/json");
            return;
        }

        if (format == "csv")
        {
            res.set_content(taskManager.exportToCSVString(), "text/csv");
        }
        else
        {
            res.set_content(taskManager.exportToJSONString(), "application/json");
        }
    });

    // ==================== Sorting ====================
    svr->Get("/api/tasks/sorted", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            std::string methodStr = req.get_param_value("method");
            std::string fieldStr = req.get_param_value("field");
            std::string directionStr = req.get_param_value("direction");

            SortMethod method = SortMethod::QUICK;
            if (methodStr.empty() || methodStr == "quick")
            {
                method = SortMethod::QUICK;
            }
            else if (methodStr == "merge")
            {
                method = SortMethod::MERGE;
            }
            else if (methodStr == "insertion")
            {
                method = SortMethod::INSERTION;
            }
            else
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json({{"error", "Invalid sort method. Use 'quick', 'merge', or 'insertion'"}}).dump(),
                    "application/json");
                return;
            }

            SortField field = SortField::PRIORITY;
            if (fieldStr.empty() || fieldStr == "priority")
            {
                field = SortField::PRIORITY;
            }
            else if (fieldStr == "deadline")
            {
                field = SortField::DEADLINE;
            }
            else if (fieldStr == "name")
            {
                field = SortField::NAME;
            }
            else
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json({{"error", "Invalid sort field. Use 'priority', 'deadline', or 'name'"}}).dump(),
                    "application/json");
                return;
            }

            bool ascending = true;
            if (directionStr.empty() || directionStr == "asc")
            {
                ascending = true;
            }
            else if (directionStr == "desc")
            {
                ascending = false;
            }
            else
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Invalid sort direction. Use 'asc' or 'desc'"}}).dump(),
                                "application/json");
                return;
            }

            std::vector<Task> tasks = taskManager.getAllTasks();
            if (method == SortMethod::QUICK)
            {
                Algorithms::quickSort(tasks, field, ascending);
            }
            else if (method == SortMethod::MERGE)
            {
                Algorithms::mergeSort(tasks, field, ascending);
            }
            else
            {
                Algorithms::insertionSort(tasks, field, ascending);
            }

            res.set_content(nlohmann::json(tasks).dump(), "application/json");
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    // ==================== Linear Search ====================
    svr->Get("/api/tasks/search", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::string query = req.get_param_value("q");
        if (query.empty())
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", "Query parameter 'q' is required"}}).dump(), "application/json");
            return;
        }

        std::vector<Task> tasks = taskManager.getAllTasks();
        std::vector<Task> results = Algorithms::linearSearchByWord(tasks, query);
        res.set_content(nlohmann::json(results).dump(), "application/json");
    });

    // ==================== Binary Search ====================
    svr->Get("/api/tasks/by-id", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            std::string idStr = req.get_param_value("id");
            if (idStr.empty())
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Query parameter 'id' is required"}}).dump(),
                                "application/json");
                return;
            }

            int id = 0;
            if (!parseIntStrict(idStr, id))
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Query parameter 'id' must be an integer"}}).dump(),
                                "application/json");
                return;
            }

            std::vector<Task> tasks = taskManager.getAllTasks();
            sortTasksById(tasks);
            int idx = Algorithms::binarySearchById(tasks, id);

            if (idx >= 0)
            {
                res.set_content(nlohmann::json(tasks[static_cast<std::size_t>(idx)]).dump(), "application/json");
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

    // ==================== Filter ====================
    svr->Get("/api/tasks/filter", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            TaskFilter filter;

            std::string statusStr = req.get_param_value("status");
            if (!statusStr.empty())
            {
                if (statusStr == "true")
                {
                    filter.status = true;
                }
                else if (statusStr == "false")
                {
                    filter.status = false;
                }
                else
                {
                    res.status = 400;
                    res.set_content(nlohmann::json({{"error", "Invalid status. Use 'true' or 'false'"}}).dump(),
                                    "application/json");
                    return;
                }
            }

            std::string minPrioStr = req.get_param_value("minPriority");
            if (!minPrioStr.empty())
            {
                int minPrio = 0;
                if (!parseIntStrict(minPrioStr, minPrio))
                {
                    res.status = 400;
                    res.set_content(
                        nlohmann::json({{"error", "Query parameter 'minPriority' must be an integer"}}).dump(),
                        "application/json");
                    return;
                }
                filter.minPriority = minPrio;
            }

            std::string maxPrioStr = req.get_param_value("maxPriority");
            if (!maxPrioStr.empty())
            {
                int maxPrio = 0;
                if (!parseIntStrict(maxPrioStr, maxPrio))
                {
                    res.status = 400;
                    res.set_content(
                        nlohmann::json({{"error", "Query parameter 'maxPriority' must be an integer"}}).dump(),
                        "application/json");
                    return;
                }
                filter.maxPriority = maxPrio;
            }

            std::string deadlineFrom = req.get_param_value("deadlineFrom");
            if (!deadlineFrom.empty())
            {
                filter.deadlineFrom = deadlineFrom;
            }

            std::string deadlineTo = req.get_param_value("deadlineTo");
            if (!deadlineTo.empty())
            {
                filter.deadlineTo = deadlineTo;
            }

            std::string tag = req.get_param_value("tag");
            if (!tag.empty())
            {
                filter.tag = tag;
            }

            std::vector<Task> tasks = taskManager.getAllTasks();
            std::vector<Task> results = Algorithms::filterTasks(tasks, filter);
            res.set_content(nlohmann::json(results).dump(), "application/json");
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    // ==================== Top-N ====================
    svr->Get("/api/tasks/top-n", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            std::string nStr = req.get_param_value("n");
            std::string methodStr = req.get_param_value("method");

            if (nStr.empty())
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Query parameter 'n' is required"}}).dump(),
                                "application/json");
                return;
            }

            int n = 0;
            if (!parseIntStrict(nStr, n))
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Query parameter 'n' must be an integer"}}).dump(),
                                "application/json");
                return;
            }

            std::vector<Task> tasks = taskManager.getAllTasks();
            std::vector<Task> results;

            if (methodStr.empty() || methodStr == "sort")
            {
                results = Algorithms::getTopNBySort(tasks, n);
            }
            else if (methodStr == "bst")
            {
                results = Algorithms::getTopNByBST(tasks, n);
            }
            else
            {
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Invalid top-n method. Use 'sort' or 'bst'"}}).dump(),
                                "application/json");
                return;
            }

            res.set_content(nlohmann::json(results).dump(), "application/json");
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    // ==================== Benchmarks ====================
    svr->Get("/api/benchmarks", [](const httplib::Request &, httplib::Response &res) {
        res.set_content(Benchmark::runAllBenchmarks().dump(), "application/json");
    });

    // ==================== Statistics ====================
    svr->Get("/api/stats", [this](const httplib::Request &, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        res.set_content(Statistics::calculateStats(taskManager.getAllTasks()).dump(), "application/json");
    });

    // ==================== Dependency Graph ====================
    svr->Get("/api/dependencies", [this](const httplib::Request &, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        res.set_content(edgesToJson(graph).dump(), "application/json");
    });

    svr->Post("/api/dependencies", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            auto json = nlohmann::json::parse(req.body);
            int taskId = json.value("taskId", 0);
            int dependsOnId = json.value("dependsOnId", 0);

            if (taskId <= 0 || dependsOnId <= 0)
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json({{"error", "Both taskId and dependsOnId must be positive integers"}}).dump(),
                    "application/json");
                return;
            }

            if (!taskManager.getTaskById(taskId) || !taskManager.getTaskById(dependsOnId))
            {
                res.status = 404;
                res.set_content(nlohmann::json({{"error", "One or both tasks not found"}}).dump(), "application/json");
                return;
            }

            // Иначе выполненная задача оказалась бы выполнена раньше своей предпосылки
            if (taskManager.getTaskById(taskId)->status && !taskManager.getTaskById(dependsOnId)->status)
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json(
                        {{"error", "Cannot add dependency: the task is already completed, but the task it depends on "
                                   "is not"}})
                        .dump(),
                    "application/json");
                return;
            }

            if (!graph.addDependency(taskId, dependsOnId))
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json({{"error", "Dependency already exists or task cannot depend on itself"}}).dump(),
                    "application/json");
                return;
            }

            if (graph.hasCycleDFS())
            {
                graph.removeDependency(taskId, dependsOnId);
                res.status = 400;
                res.set_content(nlohmann::json({{"error", "Cannot add dependency: cycle detected"}}).dump(),
                                "application/json");
                return;
            }

            res.set_content(nlohmann::json({{"status", "ok"}}).dump(), "application/json");
            persist(res);
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    svr->Delete("/api/dependencies", [this](const httplib::Request &req, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        try
        {
            std::string taskIdStr = req.get_param_value("taskId");
            std::string dependsOnIdStr = req.get_param_value("dependsOnId");
            if (taskIdStr.empty() || dependsOnIdStr.empty())
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json({{"error", "Both taskId and dependsOnId query parameters are required"}}).dump(),
                    "application/json");
                return;
            }
            int taskId = 0;
            int dependsOnId = 0;
            if (!parseIntStrict(taskIdStr, taskId) || !parseIntStrict(dependsOnIdStr, dependsOnId))
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json({{"error", "Both taskId and dependsOnId must be integers"}}).dump(),
                    "application/json");
                return;
            }

            if (taskId <= 0 || dependsOnId <= 0)
            {
                res.status = 400;
                res.set_content(
                    nlohmann::json({{"error", "Both taskId and dependsOnId must be positive integers"}}).dump(),
                    "application/json");
                return;
            }

            if (graph.removeDependency(taskId, dependsOnId))
            {
                res.set_content(nlohmann::json({{"status", "ok"}}).dump(), "application/json");
                persist(res);
            }
            else
            {
                res.status = 404;
                res.set_content(nlohmann::json({{"error", "Dependency not found"}}).dump(), "application/json");
            }
        }
        catch (const std::exception &e)
        {
            res.status = 400;
            res.set_content(nlohmann::json({{"error", e.what()}}).dump(), "application/json");
        }
    });

    svr->Get("/api/recommendations", [this](const httplib::Request &, httplib::Response &res) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto order = graph.buildRecommendationOrder(taskManager.getAllTasks());
        res.set_content(nlohmann::json(order).dump(), "application/json");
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