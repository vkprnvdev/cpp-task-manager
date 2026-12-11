#pragma once

#include "DependencyGraph.h"
#include "TaskManager.h"
#include <httplib.h>
#include <memory>
#include <mutex>

class Server
{
  private:
    TaskManager &taskManager;
    DependencyGraph &graph;
    std::unique_ptr<httplib::Server> svr;
    std::mutex mutex_;

  public:
    Server(TaskManager &tm, DependencyGraph &dg);
    void start(int port);
    void stop();
};