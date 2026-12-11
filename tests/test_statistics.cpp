#include "Statistics.h"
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
} // namespace

TEST_CASE("Statistics: empty list")
{
    std::vector<Task> tasks;
    auto stats = Statistics::calculateStats(tasks);

    CHECK(stats["total"] == 0);
    CHECK(stats["completed"] == 0);
    CHECK(stats["pending"] == 0);
    for (int p = 1; p <= 10; ++p)
    {
        CHECK(stats["byPriority"][std::to_string(p)] == 0);
    }
}

TEST_CASE("Statistics: basic counts")
{
    std::vector<Task> tasks{
        makeTask(1, "A", 5, "2026-12-10", false),
        makeTask(2, "B", 3, "2026-12-12", true),
        makeTask(3, "C", 8, "2026-12-15", false),
        makeTask(4, "D", 10, "2026-12-20", true),
        makeTask(5, "E", 1, "2026-12-25", false),
    };

    auto stats = Statistics::calculateStats(tasks);

    CHECK(stats["total"] == 5);
    CHECK(stats["completed"] == 2);
    CHECK(stats["pending"] == 3);
}

TEST_CASE("Statistics: priority distribution")
{
    std::vector<Task> tasks{
        makeTask(1, "A", 5, "2026-12-10"),
        makeTask(2, "B", 5, "2026-12-12"),
        makeTask(3, "C", 8, "2026-12-15"),
        makeTask(4, "D", 10, "2026-12-20"),
        makeTask(5, "E", 1, "2026-12-25"),
        makeTask(6, "F", 1, "2026-12-25"),
    };

    auto stats = Statistics::calculateStats(tasks);

    CHECK(stats["byPriority"]["1"] == 2);
    CHECK(stats["byPriority"]["5"] == 2);
    CHECK(stats["byPriority"]["8"] == 1);
    CHECK(stats["byPriority"]["10"] == 1);
    for (int p : {2, 3, 4, 6, 7, 9})
    {
        CHECK(stats["byPriority"][std::to_string(p)] == 0);
    }
}

TEST_CASE("Statistics: all priorities covered")
{
    std::vector<Task> tasks;
    for (int p = 1; p <= 10; ++p)
    {
        tasks.push_back(makeTask(p, "Task", p, "2026-12-10"));
    }

    auto stats = Statistics::calculateStats(tasks);

    CHECK(stats["total"] == 10);
    for (int p = 1; p <= 10; ++p)
    {
        CHECK(stats["byPriority"][std::to_string(p)] == 1);
    }
}

TEST_CASE("Statistics: completed/pending with mixed priorities")
{
    std::vector<Task> tasks{
        makeTask(1, "A", 5, "2026-12-10", true),
        makeTask(2, "B", 5, "2026-12-12", false),
        makeTask(3, "C", 8, "2026-12-15", true),
        makeTask(4, "D", 8, "2026-12-20", false),
    };

    auto stats = Statistics::calculateStats(tasks);

    CHECK(stats["total"] == 4);
    CHECK(stats["completed"] == 2);
    CHECK(stats["pending"] == 2);
    CHECK(stats["byPriority"]["5"] == 2);
    CHECK(stats["byPriority"]["8"] == 2);
}