#pragma once

#include "DependencyGraph.h"
#include "TaskManager.h"
#include <httplib.h>
#include <memory>
#include <mutex>
#include <string>

class Server
{
  private:
    TaskManager &taskManager;
    DependencyGraph &graph;
    std::unique_ptr<httplib::Server> svr;
    std::mutex mutex_;
    std::string dataDir_;

    void persist(httplib::Response &res) const;

  public:
    // An empty dataDir keeps everything in memory (used by the tests)
    Server(TaskManager &tm, DependencyGraph &dg, std::string dataDir = "");
    void start(int port);
    void stop();

    bool loadData(std::string &errorMsg);
    bool saveData(std::string &errorMsg) const;
};