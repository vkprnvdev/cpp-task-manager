#include "Statistics.h"

nlohmann::json Statistics::calculateStats(const std::vector<Task> &tasks)
{
    nlohmann::json byPriority = nlohmann::json::object();
    for (int p = 1; p <= 10; ++p)
    {
        byPriority[std::to_string(p)] = 0;
    }

    int completed = 0;
    for (const Task &t : tasks)
    {
        if (t.status)
        {
            ++completed;
        }
        if (t.priority >= 1 && t.priority <= 10)
        {
            byPriority[std::to_string(t.priority)] = byPriority[std::to_string(t.priority)].get<int>() + 1;
        }
    }

    return {
        {"total", static_cast<int>(tasks.size())},
        {"completed", completed},
        {"pending", static_cast<int>(tasks.size()) - completed},
        {"byPriority", byPriority}
    };
}