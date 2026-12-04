#include "DependencyGraph.h"
#include <doctest/doctest.h>

namespace
{
Task makeTask(int id, int priority, const std::string &deadline = "2026-12-31")
{
    Task t;
    t.id = id;
    t.name = "task" + std::to_string(id);
    t.priority = priority;
    t.deadline = deadline;
    return t;
}

std::vector<int> ids(const std::vector<Task> &tasks)
{
    std::vector<int> result;
    for (const Task &t : tasks)
    {
        result.push_back(t.id);
    }
    return result;
}
} // namespace

TEST_CASE("DependencyGraph: addDependency")
{
    DependencyGraph g;

    CHECK(g.addDependency(2, 1));
    CHECK_FALSE(g.addDependency(2, 1)); // дубликат
    CHECK_FALSE(g.addDependency(3, 3)); // петля

    const auto &adj = g.getAdjacencyList();
    REQUIRE(adj.count(1) == 1);
    CHECK(adj.at(1) == std::vector<int>{2}); // ребро 1 -> 2: сначала 1, потом 2
    CHECK(adj.count(2) == 1);
}

TEST_CASE("DependencyGraph: removeDependency")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 1);

    CHECK(g.removeDependency(2, 1));
    CHECK_FALSE(g.removeDependency(2, 1));
    CHECK_FALSE(g.removeDependency(5, 9));
    CHECK(g.getAdjacencyList().at(1) == std::vector<int>{3});
}

TEST_CASE("DependencyGraph: removeTask удаляет входящие и исходящие рёбра")
{
    DependencyGraph g;
    g.addDependency(2, 1); // 1 -> 2
    g.addDependency(3, 2); // 2 -> 3
    g.addDependency(4, 2); // 2 -> 4

    g.removeTask(2);

    const auto &adj = g.getAdjacencyList();
    CHECK(adj.count(2) == 0);
    CHECK(adj.at(1).empty());
    CHECK(adj.at(3).empty());
}

TEST_CASE("DependencyGraph: clear")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.clear();
    CHECK(g.getAdjacencyList().empty());
}

TEST_CASE("DependencyGraph: hasCycleDFS")
{
    DependencyGraph g;
    CHECK_FALSE(g.hasCycleDFS()); // пустой граф

    g.addDependency(2, 1);
    g.addDependency(3, 2);
    CHECK_FALSE(g.hasCycleDFS()); // цепочка

    g.addDependency(1, 3); // 1 -> 2 -> 3 -> 1
    CHECK(g.hasCycleDFS());

    g.removeDependency(1, 3);
    CHECK_FALSE(g.hasCycleDFS());
}

TEST_CASE("DependencyGraph: цикл в отдельной компоненте и ромб без цикла")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 1);
    g.addDependency(4, 2);
    g.addDependency(4, 3); // ромб - это не цикл
    CHECK_FALSE(g.hasCycleDFS());

    g.addDependency(11, 10);
    g.addDependency(10, 11); // двойной цикл в другой компоненте
    CHECK(g.hasCycleDFS());
}

TEST_CASE("DependencyGraph: порядок учитывает зависимости важнее приоритета")
{
    DependencyGraph g;
    g.addDependency(2, 1); // 2 зависит от 1

    std::vector<Task> tasks = {makeTask(2, 10), makeTask(1, 1)};
    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{1, 2});
}

TEST_CASE("DependencyGraph: независимые задачи идут по убыванию приоритета")
{
    DependencyGraph g;
    std::vector<Task> tasks = {makeTask(1, 3), makeTask(2, 9), makeTask(3, 5)};
    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{2, 3, 1});
}

TEST_CASE("DependencyGraph: ромб")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 1);
    g.addDependency(4, 2);
    g.addDependency(4, 3);

    std::vector<Task> tasks = {makeTask(1, 5), makeTask(2, 3), makeTask(3, 8), makeTask(4, 10)};
    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{1, 3, 2, 4});
}

TEST_CASE("DependencyGraph: при равном приоритете - ранний дедлайн, затем меньший id")
{
    DependencyGraph g;
    std::vector<Task> tasks = {makeTask(1, 5, "2026-12-10"), makeTask(2, 5, "2026-12-01"),
                               makeTask(3, 5, "2026-12-01")};
    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{2, 3, 1});
}

TEST_CASE("DependencyGraph: цикл -> пустой порядок")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(1, 2);

    std::vector<Task> tasks = {makeTask(1, 5), makeTask(2, 5)};
    CHECK(g.buildRecommendationOrder(tasks).empty());
}

TEST_CASE("DependencyGraph: рёбра к неизвестным id игнорируются")
{
    DependencyGraph g;
    g.addDependency(2, 99); // 99 нет в списке задач
    g.addDependency(98, 1);

    std::vector<Task> tasks = {makeTask(1, 2), makeTask(2, 7)};
    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{2, 1});
}

TEST_CASE("DependencyGraph: пустой список задач")
{
    DependencyGraph g;
    CHECK(g.buildRecommendationOrder({}).empty());
}
