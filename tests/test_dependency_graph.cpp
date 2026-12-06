#include "DependencyGraph.h"
#include "Task.h"
#include <doctest/doctest.h>

namespace
{
Task makeTask(int id, const std::string &name, int priority, const std::string &deadline, bool status = false,
              const std::vector<std::string> &tags = {})
{
    Task t;
    t.id = id;
    t.name = name;
    t.priority = priority;
    t.status = status;
    t.deadline = deadline;
    t.tags = tags;
    return t;
}

std::vector<int> ids(const std::vector<Task> &tasks)
{
    std::vector<int> result;
    for (const Task &t : tasks)
        result.push_back(t.id);
    return result;
}
} // namespace

TEST_CASE("DependencyGraph: addDependency and removeDependency")
{
    DependencyGraph g;

    CHECK(g.addDependency(2, 1));  // 2 зависит от 1
    CHECK(g.addDependency(3, 1));  // 3 зависит от 1
    CHECK(g.addDependency(4, 2));  // 4 зависит от 2
    CHECK(g.addDependency(4, 3));  // 4 зависит от 3

    // Дубликат не добавляется
    CHECK_FALSE(g.addDependency(2, 1));

    // Петля на себя не добавляется
    CHECK_FALSE(g.addDependency(5, 5));

    // Удаление существующего
    CHECK(g.removeDependency(2, 1));
    CHECK_FALSE(g.removeDependency(2, 1)); // уже удалено
    CHECK_FALSE(g.removeDependency(99, 1)); // несуществующее
}

TEST_CASE("DependencyGraph: hasCycleDFS detects cycles")
{
    DependencyGraph g;

    // Нет циклов
    g.addDependency(2, 1);
    g.addDependency(3, 2);
    CHECK_FALSE(g.hasCycleDFS());

    // Цикл: 1 -> 2 -> 3 -> 1 (добавляем рёбра по одному, проверяем после каждого)
    DependencyGraph g2;
    g2.addDependency(2, 1);
    g2.addDependency(3, 2);
    CHECK_FALSE(g2.hasCycleDFS());
    // Попытка добавить 1->3 создаст цикл, должна быть отклонена
    CHECK_FALSE(g2.addDependency(1, 3));
    CHECK_FALSE(g2.hasCycleDFS()); // граф остался ацикличным

    // Цикл из двух вершин
    DependencyGraph g3;
    g3.addDependency(2, 1);
    CHECK_FALSE(g3.hasCycleDFS());
    CHECK_FALSE(g3.addDependency(1, 2)); // отклонено, так как создаёт цикл
    CHECK_FALSE(g3.hasCycleDFS());
}

TEST_CASE("DependencyGraph: addDependency rejects edge creating cycle")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 2);

    // Попытка добавить 1 -> 3 создаст цикл 1->2->3->1, должна быть отклонена
    CHECK_FALSE(g.addDependency(1, 3));
    CHECK_FALSE(g.hasCycleDFS()); // граф остался ацикличным
}

TEST_CASE("DependencyGraph: removeTask removes vertex and edges")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 1);
    g.addDependency(4, 2);
    g.addDependency(4, 3);

    g.removeTask(1);

    // Рёбра из 1 удалены, 2 и 3 больше не имеют входящих от 1
    // Но 4 всё ещё зависит от 2 и 3
    const auto &adj = g.getAdjacencyList();
    CHECK(adj.find(1) == adj.end());
    CHECK(adj.at(2).size() == 1); // 4
    CHECK(adj.at(3).size() == 1); // 4
    // 4 может не быть в adjList, если у неё нет исходящих рёбер
    if (adj.find(4) != adj.end())
    {
        CHECK(adj.at(4).empty());
    }
}

TEST_CASE("DependencyGraph: clear removes everything")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 2);
    g.clear();
    CHECK(g.getAdjacencyList().empty());
    CHECK_FALSE(g.hasCycleDFS());
}

TEST_CASE("DependencyGraph: buildRecommendationOrder topological sort with priority")
{
    DependencyGraph g;
    // 1 -> 2, 1 -> 3, 2 -> 4, 3 -> 4
    g.addDependency(2, 1);
    g.addDependency(3, 1);
    g.addDependency(4, 2);
    g.addDependency(4, 3);

    std::vector<Task> tasks{
        makeTask(1, "A", 5, "2026-12-10"),
        makeTask(2, "B", 7, "2026-12-12"),
        makeTask(3, "C", 7, "2026-12-11"), // тот же приоритет, раньше дедлайн
        makeTask(4, "D", 3, "2026-12-15"),
    };

    auto order = g.buildRecommendationOrder(tasks);
    auto orderedIds = ids(order);

    // 1 должна быть первой (нет зависимостей)
    CHECK(orderedIds[0] == 1);

    // 2 и 3 зависят от 1, приоритет одинаковый (7), но у 3 раньше дедлайн -> 3 раньше 2
    CHECK(orderedIds[1] == 3);
    CHECK(orderedIds[2] == 2);

    // 4 последняя (зависит от 2 и 3)
    CHECK(orderedIds[3] == 4);
}

TEST_CASE("DependencyGraph: buildRecommendationOrder includes independent tasks")
{
    DependencyGraph g;
    g.addDependency(2, 1);

    std::vector<Task> tasks{
        makeTask(1, "A", 5, "2026-12-10"),
        makeTask(2, "B", 7, "2026-12-12"),
        makeTask(3, "C", 10, "2026-12-01"), // независимая, высокий приоритет
        makeTask(4, "D", 1, "2026-12-20"),  // независимая, низкий приоритет
    };

    auto order = g.buildRecommendationOrder(tasks);
    auto orderedIds = ids(order);

    // 3 (приор 10) должна быть первой среди доступных
    CHECK(orderedIds[0] == 3);
    // 1 (нет депенденсий) следующая
    CHECK(orderedIds[1] == 1);
    // 2 зависит от 1
    CHECK(orderedIds[2] == 2);
    // 4 (приор 1) последняя
    CHECK(orderedIds[3] == 4);
}

TEST_CASE("DependencyGraph: buildRecommendationOrder handles empty graph")
{
    DependencyGraph g;
    std::vector<Task> tasks{
        makeTask(1, "A", 5, "2026-12-10"),
        makeTask(2, "B", 3, "2026-12-12"),
    };
    auto order = g.buildRecommendationOrder(tasks);
    CHECK(order.size() == 2);
    // Сортировка по приоритету (нет зависимостей)
    CHECK(ids(order) == std::vector<int>{1, 2}); // 5 > 3
}