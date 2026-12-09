#include "DependencyGraph.h"
#include <cstddef>
#include <utility>

namespace
{
    constexpr int WHITE = 0; //ещё не посещали
    constexpr int GRAY = 1; //сейчас в «текущем пути» — зашли, но не вышли
    constexpr int BLACK = 2; //обработана полностью, все её потомки пройдены
} // namespace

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
    std::unordered_map<int, int> color;

    for (const auto &start : adjList)
    {
        if (color[start.first] != WHITE)
        {
            continue; // уже обработана из другой отправной точки
        }

        // Стек: (вершина, номер следующего ребёнка). Так обход не упадёт
        // по стеку вызовов на длинной цепочке зависимостей.
        std::vector<std::pair<int, std::size_t>> stack;
        stack.push_back({start.first, 0});
        color[start.first] = GRAY;

        while (!stack.empty())
        {
            const int node = stack.back().first;
            const auto edges = adjList.find(node);

            if (edges != adjList.end() && stack.back().second < edges->second.size())
            {
                const int next = edges->second[stack.back().second];
                ++stack.back().second;

                if (color[next] == GRAY)
                {
                    return true; // обратное ребро на серую вершину = цикл
                }
                if (color[next] == WHITE)
                {
                    color[next] = GRAY;
                    stack.push_back({next, 0});
                }
            }
            else
            {
                color[node] = BLACK;
                stack.pop_back();
            }
        }
    }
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