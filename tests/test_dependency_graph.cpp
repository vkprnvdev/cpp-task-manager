#include "DependencyGraph.h"
#include <doctest/doctest.h>

#include <vector>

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