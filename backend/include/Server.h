#pragma once

#include "DependencyGraph.h"
#include "TaskManager.h"
#include <httplib.h>
#include <memory>

class Server
{
  private:
    TaskManager &taskManager;
    DependencyGraph &graph;
    std::unique_ptr<httplib::Server> svr;

  public:
    Server(TaskManager &tm, DependencyGraph &dg);
    void start(int port);
    void stop();
};