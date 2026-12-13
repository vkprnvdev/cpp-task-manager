#include "DependencyGraph.h"
#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace
{
Task makeTask(int id, int priority, const std::string &deadline = "2026-12-31", bool status = false)
{
    Task t;
    t.id = id;
    t.name = "task" + std::to_string(id);
    t.priority = priority;
    t.status = status;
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

TEST_CASE("DependencyGraph: addDependency создаёт ребро dependsOn -> task")
{
    DependencyGraph g;

    CHECK(g.addDependency(2, 1));       // 1 -> 2: сначала 1, потом 2
    CHECK_FALSE(g.addDependency(2, 1)); // дубликат
    CHECK_FALSE(g.addDependency(3, 3)); // петля

    const auto &adj = g.getAdjacencyList();
    REQUIRE(adj.count(1) == 1);
    CHECK(adj.at(1) == std::vector<int>{2});
    CHECK(adj.count(2) == 1);
    CHECK(adj.at(2).empty());
    CHECK(adj.count(3) == 0);
}

TEST_CASE("DependencyGraph: removeDependency удаляет только нужное ребро")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 1);

    CHECK(g.removeDependency(2, 1));
    CHECK_FALSE(g.removeDependency(2, 1)); // уже удалено
    CHECK_FALSE(g.removeDependency(5, 9)); // такого ребра нет

    CHECK(g.getAdjacencyList().at(1) == std::vector<int>{3});
    CHECK(g.getAdjacencyList().at(2).empty());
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
    CHECK(adj.at(4).empty());
}

TEST_CASE("DependencyGraph: hasCycleDFS на пустом графе и цепочке")
{
    DependencyGraph g;
    CHECK_FALSE(g.hasCycleDFS());

    g.addDependency(2, 1);
    g.addDependency(3, 2);
    CHECK_FALSE(g.hasCycleDFS());
}

TEST_CASE("DependencyGraph: hasCycleDFS находит цикл и не путает его с ромбом")
{
    DependencyGraph romb;
    romb.addDependency(2, 1);
    romb.addDependency(3, 1);
    romb.addDependency(4, 2);
    romb.addDependency(4, 3);
    CHECK_FALSE(romb.hasCycleDFS()); // ромб - это не цикл

    DependencyGraph cycle;
    cycle.addDependency(2, 1);
    cycle.addDependency(3, 2);
    cycle.addDependency(1, 3); // 1 -> 2 -> 3 -> 1
    CHECK(cycle.hasCycleDFS());

    cycle.removeDependency(1, 3);
    CHECK_FALSE(cycle.hasCycleDFS());
}

TEST_CASE("DependencyGraph: hasCycleDFS проверяет все компоненты связности")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 2); // первая компонента: цепочка без цикла

    g.addDependency(11, 10);
    g.addDependency(10, 11); // цикл во второй компоненте

    CHECK(g.hasCycleDFS());
}

TEST_CASE("DependencyGraph: порядок ставит зависимости раньше приоритета")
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

TEST_CASE("DependencyGraph: ромбовидные зависимости")
{
    DependencyGraph g;
    g.addDependency(2, 1);
    g.addDependency(3, 1);
    g.addDependency(4, 2);
    g.addDependency(4, 3);

    std::vector<Task> tasks = {makeTask(1, 5), makeTask(2, 3), makeTask(3, 8), makeTask(4, 10)};

    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{1, 3, 2, 4});
}

TEST_CASE("DependencyGraph: при равном приоритете решают дедлайн и id")
{
    DependencyGraph g;
    std::vector<Task> tasks = {makeTask(1, 5, "2026-12-10"), makeTask(2, 5, "2026-12-01"),
                               makeTask(3, 5, "2026-12-01")};

    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{2, 3, 1});
}

TEST_CASE("DependencyGraph: цикл делает порядок невозможным")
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

TEST_CASE("DependencyGraph: порядок включает все задачи, в том числе выполненные")
{
    DependencyGraph g;
    std::vector<Task> tasks = {makeTask(1, 5, "2026-12-31", true), makeTask(2, 8)};

    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{2, 1});
}

TEST_CASE("DependencyGraph: выполненная задача с низким приоритетом не задерживает зависимые")
{
    DependencyGraph g;
    g.addDependency(2, 1); // 2 зависит от 1, а 1 уже выполнена

    std::vector<Task> tasks = {makeTask(1, 1, "2026-12-31", true), makeTask(2, 9), makeTask(3, 4)};
    // 2 свободна и важнее 3; выполненная 1 уходит в конец
    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{2, 3, 1});
}

TEST_CASE("DependencyGraph: невыполненная предпосылка по-прежнему держит задачу")
{
    DependencyGraph g;
    g.addDependency(3, 2); // 3 зависит от 2
    g.addDependency(2, 1); // 2 зависит от выполненной 1

    std::vector<Task> tasks = {makeTask(1, 10, "2026-12-31", true), makeTask(2, 1), makeTask(3, 10),
                               makeTask(4, 5)};
    CHECK(ids(g.buildRecommendationOrder(tasks)) == std::vector<int>{4, 2, 3, 1});
}

TEST_CASE("DependencyGraph: пустой список задач даёт пустой порядок")
{
    DependencyGraph g;
    CHECK(g.buildRecommendationOrder({}).empty());
}