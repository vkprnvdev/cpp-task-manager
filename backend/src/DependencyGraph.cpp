#include "DependencyGraph.h"
#include <cstddef>
#include <utility>

namespace
{
// true, если задача a должна идти раньше b: выше приоритет (10 > 1),
// при равенстве - более ранний дедлайн (YYYY-MM-DD сравнивается как строка), затем меньший id
bool hasHigherPriority(const Task &a, const Task &b)
{
    if (a.priority != b.priority)
    {
        return a.priority > b.priority;
    }
    if (a.deadline != b.deadline)
    {
        return a.deadline < b.deadline;
    }
    return a.id < b.id;
}

// Ручная бинарная куча (max-heap) по индексам в массиве задач
class TaskHeap
{
  private:
    const std::vector<Task> &tasks;
    std::vector<std::size_t> data;

    bool before(std::size_t i, std::size_t j) const
    {
        return hasHigherPriority(tasks[data[i]], tasks[data[j]]);
    }

    void siftUp(std::size_t i)
    {
        while (i > 0)
        {
            std::size_t parent = (i - 1) / 2;
            if (!before(i, parent))
            {
                break;
            }
            std::swap(data[i], data[parent]);
            i = parent;
        }
    }

    void siftDown(std::size_t i)
    {
        const std::size_t n = data.size();
        while (true)
        {
            std::size_t left = 2 * i + 1;
            std::size_t right = left + 1;
            std::size_t best = i;
            if (left < n && before(left, best))
            {
                best = left;
            }
            if (right < n && before(right, best))
            {
                best = right;
            }
            if (best == i)
            {
                break;
            }
            std::swap(data[i], data[best]);
            i = best;
        }
    }

  public:
    explicit TaskHeap(const std::vector<Task> &t) : tasks(t)
    {
    }

    bool empty() const
    {
        return data.empty();
    }

    void push(std::size_t taskIndex)
    {
        data.push_back(taskIndex);
        siftUp(data.size() - 1);
    }

    std::size_t pop()
    {
        std::size_t top = data.front();
        data.front() = data.back();
        data.pop_back();
        if (!data.empty())
        {
            siftDown(0);
        }
        return top;
    }
};

enum Color
{
    WHITE = 0,
    GRAY = 1,
    BLACK = 2
};
} // namespace

bool DependencyGraph::addDependency(int taskId, int dependsOnId)
{
    if (taskId == dependsOnId)
    {
        return false; // петля
    }

    std::vector<int> &dependents = adjList[dependsOnId];
    for (std::size_t i = 0; i < dependents.size(); ++i)
    {
        if (dependents[i] == taskId)
        {
            return false; // дубликат
        }
    }

    dependents.push_back(taskId);
    adjList[taskId]; // гарантируем, что обе вершины есть в графе
    return true;
}

bool DependencyGraph::removeDependency(int taskId, int dependsOnId)
{
    auto it = adjList.find(dependsOnId);
    if (it == adjList.end())
    {
        return false;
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
    adjList.erase(taskId); // исходящие рёбра

    for (auto &entry : adjList) // входящие рёбра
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
    // Итеративный DFS (3 цвета), чтобы не упасть по стеку на длинных цепочках.
    // Серая вершина в стеке встречена повторно -> обратное ребро -> цикл.
    std::unordered_map<int, int> color;

    for (const auto &entry : adjList)
    {
        if (color[entry.first] != WHITE)
        {
            continue;
        }

        std::vector<std::pair<int, std::size_t>> stack; // (вершина, индекс следующего ребёнка)
        stack.emplace_back(entry.first, 0);
        color[entry.first] = GRAY;

        while (!stack.empty())
        {
            int node = stack.back().first;
            auto it = adjList.find(node);

            if (it != adjList.end() && stack.back().second < it->second.size())
            {
                int child = it->second[stack.back().second++];
                int childColor = color[child];
                if (childColor == GRAY)
                {
                    return true;
                }
                if (childColor == WHITE)
                {
                    color[child] = GRAY;
                    stack.emplace_back(child, 0);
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

std::vector<Task> DependencyGraph::buildRecommendationOrder(const std::vector<Task> &tasks) const
{
    // Алгоритм Кана: на каждом шаге из "готовых" задач (все prerequisites выполнены)
    // берём самую приоритетную. Рёбра, ведущие к id, которых нет в tasks, игнорируются.
    std::unordered_map<int, std::size_t> indexById;
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        indexById.emplace(tasks[i].id, i);
    }

    std::vector<int> inDegree(tasks.size(), 0);
    for (const auto &entry : adjList)
    {
        if (indexById.find(entry.first) == indexById.end())
        {
            continue;
        }
        for (std::size_t k = 0; k < entry.second.size(); ++k)
        {
            auto target = indexById.find(entry.second[k]);
            if (target != indexById.end())
            {
                ++inDegree[target->second];
            }
        }
    }

    TaskHeap ready(tasks);
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        if (inDegree[i] == 0)
        {
            ready.push(i);
        }
    }

    std::vector<Task> order;
    order.reserve(tasks.size());

    while (!ready.empty())
    {
        std::size_t current = ready.pop();
        order.push_back(tasks[current]);

        auto it = adjList.find(tasks[current].id);
        if (it == adjList.end())
        {
            continue;
        }
        for (std::size_t k = 0; k < it->second.size(); ++k)
        {
            auto target = indexById.find(it->second[k]);
            if (target == indexById.end())
            {
                continue;
            }
            if (--inDegree[target->second] == 0)
            {
                ready.push(target->second);
            }
        }
    }

    if (order.size() != tasks.size())
    {
        return {}; // в графе есть цикл - порядок построить нельзя
    }
    return order;
}

const std::unordered_map<int, std::vector<int>> &DependencyGraph::getAdjacencyList() const
{
    return adjList;
}
