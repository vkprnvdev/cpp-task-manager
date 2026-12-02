#include "DependencyGraph.h"
#include "Server.h"
#include "TaskManager.h"

int main()
{
    TaskManager tm;
    DependencyGraph dg;
    Server server(tm, dg);

    server.start(8080);
    return 0;
}