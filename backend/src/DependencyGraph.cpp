#include "DependencyGraph.h"
#include <cstddef>
#include <utility>

namespace
{
constexpr int WHITE = 0; // ещё не посещали
constexpr int GRAY = 1;  // сейчас в «текущем пути» — зашли, но не вышли
constexpr int BLACK = 2; // обработана полностью, все её потомки пройдены

// Критерий "должна идти раньше": невыполненная раньше выполненной (выполненные
// уже не нужно делать, им место в конце), затем выше приоритет (10 > 1), затем
// более ранний дедлайн (YYYY-MM-DD сравнивается лексикографически), затем меньший id.
bool goesBefore(const Task &a, const Task &b)
{
    if (a.status != b.status)
    {
        return !a.status;
    }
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

// Двоичная куча (max-heap) по индексам задач: на вершине самая приоритетная.
// Заменяет std::priority_queue, который запрещён ТЗ.
class ReadyHeap
{
  private:
    const std::vector<Task> &tasks;
    std::vector<std::size_t> heap;

    bool outranks(std::size_t i, std::size_t j) const
    {
        return goesBefore(tasks[heap[i]], tasks[heap[j]]);
    }

    void swapAt(std::size_t i, std::size_t j)
    {
        const std::size_t tmp = heap[i];
        heap[i] = heap[j];
        heap[j] = tmp;
    }

    void siftUp(std::size_t i)
    {
        while (i > 0)
        {
            const std::size_t parent = (i - 1) / 2;
            if (!outranks(i, parent))
            {
                break;
            }
            swapAt(i, parent);
            i = parent;
        }
    }

    void siftDown(std::size_t i)
    {
        const std::size_t size = heap.size();
        while (true)
        {
            const std::size_t left = 2 * i + 1;
            const std::size_t right = left + 1;
            std::size_t best = i;
            if (left < size && outranks(left, best))
            {
                best = left;
            }
            if (right < size && outranks(right, best))
            {
                best = right;
            }
            if (best == i)
            {
                break;
            }
            swapAt(i, best);
            i = best;
        }
    }

  public:
    explicit ReadyHeap(const std::vector<Task> &taskList) : tasks(taskList)
    {
    }

    bool empty() const
    {
        return heap.empty();
    }

    void push(std::size_t taskIndex)
    {
        heap.push_back(taskIndex);
        siftUp(heap.size() - 1);
    }

    std::size_t pop()
    {
        const std::size_t top = heap.front();
        heap.front() = heap.back();
        heap.pop_back();
        if (!heap.empty())
        {
            siftDown(0);
        }
        return top;
    }
};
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

std::vector<Task> DependencyGraph::buildRecommendationOrder(const std::vector<Task> &tasks) const
{
    std::unordered_map<int, std::size_t> indexById;
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        indexById.emplace(tasks[i].id, i);
    }

    // Входящая степень = число предпосылок, которые ещё не выполнены.
    // Выполненная предпосылка задачу уже не держит, иначе выполненная задача
    // с низким приоритетом тормозила бы всю цепочку за собой.
    // Рёбра к id, которых нет в tasks, игнорируются.
    std::vector<int> inDegree(tasks.size(), 0);
    for (const auto &edges : adjList)
    {
        const auto source = indexById.find(edges.first);
        if (source == indexById.end() || tasks[source->second].status)
        {
            continue;
        }
        for (std::size_t k = 0; k < edges.second.size(); ++k)
        {
            const auto target = indexById.find(edges.second[k]);
            if (target != indexById.end())
            {
                ++inDegree[target->second];
            }
        }
    }

    ReadyHeap ready(tasks);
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
        const std::size_t current = ready.pop();
        order.push_back(tasks[current]);

        // Рёбра выполненной задачи не учитывались во входящей степени,
        // поэтому и уменьшать по ним нечего
        const auto edges = adjList.find(tasks[current].id);
        if (tasks[current].status || edges == adjList.end())
        {
            continue;
        }
        for (std::size_t k = 0; k < edges->second.size(); ++k)
        {
            const auto next = indexById.find(edges->second[k]);
            if (next == indexById.end())
            {
                continue;
            }
            --inDegree[next->second];
            if (inDegree[next->second] == 0)
            {
                ready.push(next->second);
            }
        }
    }

    if (order.size() != tasks.size())
    {
        return {}; // в графе цикл - корректный порядок не существует
    }
    return order;
}

const std::unordered_map<int, std::vector<int>> &DependencyGraph::getAdjacencyList() const
{
    return adjList;
}