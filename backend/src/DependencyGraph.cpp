#include "DependencyGraph.h"
#include <cstddef>

bool DependencyGraph::addDependency(int taskId, int dependsOnId)
{
    if (taskId == dependsOnId)
    {
        return false; // задача не может зависеть сама от себя
    }

    std::vector<int> &dependents = adjList[dependsOnId];
    for (std::size_t i = 0; i < dependents.size(); ++i)
    {
        if (dependents[i] == taskId)
        {
            return false; // такое ребро уже есть
        }
    }

    dependents.push_back(taskId);
    adjList[taskId]; // обе вершины должны присутствовать в графе
    return true;
}

bool DependencyGraph::removeDependency(int taskId, int dependsOnId)
{
    auto it = adjList.find(dependsOnId);
    if (it == adjList.end())
    {
        return false; // такой предпосылки вообще нет в графе
    }

    std::vector<int> &dependents = it->second;
    for (std::size_t i = 0; i < dependents.size(); ++i)
    {
        if (dependents[i] == taskId)
        {
            dependents.erase(dependents.begin() + static_cast<std::ptrdiff_t>(i));
            return true;
        }
    }
    return false;
}





void DependencyGraph::removeTask(int taskId)
{
    adjList.erase(taskId); // исходящие рёбра задачи

    for (auto &entry : adjList) // входящие рёбра: чистим чужие списки
    {
        std::vector<int> &dependents = entry.second;
        std::size_t write = 0;
        for (std::size_t read = 0; read < dependents.size(); ++read)
        {
            if (dependents[read] != taskId)
            {
                dependents[write++] = dependents[read];
            }
        }
        dependents.resize(write);
    }
}

void DependencyGraph::clear()
{
    adjList.clear();
}

bool DependencyGraph::hasCycleDFS() const
{
    // TODO (Роль 3): Поиск цикла через DFS
    return false;
}

std::vector<Task> DependencyGraph::buildRecommendationOrder(const std::vector<Task> & /*tasks*/) const
{
    // TODO (Роль 3): Топологическая сортировка с приоритетом (10 > 1)
    return {};
}

const std::unordered_map<int, std::vector<int>> &DependencyGraph::getAdjacencyList() const
{
    return adjList;
}