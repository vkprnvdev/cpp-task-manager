#pragma once

#include "DependencyGraph.h"
#include "TaskManager.h"

class Server
{
  private:
    TaskManager &taskManager;
    DependencyGraph &graph;

  public:
    Server(TaskManager &tm, DependencyGraph &dg);
    void start(int port);
};