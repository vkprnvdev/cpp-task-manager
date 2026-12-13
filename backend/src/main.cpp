#include "DependencyGraph.h"
#include "Server.h"
#include "TaskManager.h"
#include <iostream>
#include <string>

int main()
{
    TaskManager tm;
    DependencyGraph dg;
    // Tasks and dependencies are kept in ./data so they survive a server restart
    Server server(tm, dg, "data");

    std::string errorMsg;
    if (!server.loadData(errorMsg))
    {
        // Starting empty would overwrite the user's file on the first change, so stop instead
        std::cerr << "Failed to load saved data: " << errorMsg << std::endl;
        std::cerr << "Fix or remove the file and start the server again." << std::endl;
        return 1;
    }

    server.start(8080);
    return 0;
}
