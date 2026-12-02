#pragma once

#include "Task.h"
#include <unordered_map>
#include <vector>

class DependencyGraph
{
  private:
    // Список смежности: prerequisiteId -> список задач, которые зависят от неё
    // Если A зависит от B, храним ребро B -> A (сначала выполняем B, потом A)
    std::unordered_map<int, std::vector<int>> adjList;

  public:
    // Задача taskId зависит от dependsOnId (сначала dependsOnId, затем taskId)
    bool addDependency(int taskId, int dependsOnId);
    bool removeDependency(int taskId, int dependsOnId);
    void removeTask(int taskId);
    void clear();

    // Проверка на циклы с помощью DFS (3 цвета: white/gray/black)
    bool hasCycleDFS() const;

    // Рекомендованный порядок выполнения с учётом зависимостей и приоритетов (10 > 1)
    std::vector<Task> buildRecommendationOrder(const std::vector<Task> &tasks) const;

    const std::unordered_map<int, std::vector<int>> &getAdjacencyList() const;
};