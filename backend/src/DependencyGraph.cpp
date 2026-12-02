#include "DependencyGraph.h"

bool DependencyGraph::addDependency(int /*taskId*/, int /*dependsOnId*/)
{
    // TODO (Роль 3): Добавить ребро dependsOnId -> taskId (без дубликатов и петель)
    return false;
}

bool DependencyGraph::removeDependency(int /*taskId*/, int /*dependsOnId*/)
{
    // TODO (Роль 3): Удалить ребро dependsOnId -> taskId
    return false;
}

void DependencyGraph::removeTask(int /*taskId*/)
{
    // TODO (Роль 3): Удалить вершину и все входящие/исходящие рёбра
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