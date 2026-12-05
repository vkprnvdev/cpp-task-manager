#include "Algorithms.h"
#include <doctest/doctest.h>

#include <random>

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
    {
        result.push_back(t.id);
    }
    return result;
}

// Набор, где у поля есть повторы: проверяем и сам порядок, и разрешение равенства по id
std::vector<Task> sampleTasks()
{
    return {
        makeTask(4, "Deploy", 7, "2026-12-20"),        makeTask(1, "Write report", 3, "2026-12-10"),
        makeTask(5, "Backend tests", 7, "2026-12-05"), makeTask(2, "Call team", 10, "2026-12-31"),
        makeTask(3, "Analysis", 3, "2026-12-10"),
    };
}

// Случайные задачи с фиксированным зерном: тест каждый раз видит одни и те же данные
std::vector<Task> randomTasks(int count)
{
    std::mt19937 gen(304);
    std::uniform_int_distribution<int> priority(1, 10);
    std::uniform_int_distribution<int> day(1, 28);
    std::uniform_int_distribution<int> letter(0, 25);

    std::vector<Task> tasks;
    for (int i = 1; i <= count; i++)
    {
        std::string name;
        for (int k = 0; k < 5; k++)
        {
            name += static_cast<char>('a' + letter(gen));
        }
        int d = day(gen);
        std::string deadline = std::string("2026-12-") + (d < 10 ? "0" : "") + std::to_string(d);
        tasks.push_back(makeTask(i, name, priority(gen), deadline));
    }
    return tasks;
}

using SortFunction = void (*)(std::vector<Task> &, SortField, bool);

const SortFunction SORTS[] = {Algorithms::quickSort, Algorithms::mergeSort, Algorithms::insertionSort};
const char *const SORT_NAMES[] = {"quickSort", "mergeSort", "insertionSort"};
} // namespace

TEST_CASE("Algorithms: sorting by every field and direction")
{
    for (int s = 0; s < 3; s++)
    {
        CAPTURE(SORT_NAMES[s]);
        std::vector<Task> tasks = sampleTasks();

        SORTS[s](tasks, SortField::PRIORITY, true);
        CHECK(ids(tasks) == std::vector<int>{1, 3, 4, 5, 2}); // 3,3,7,7,10; при равенстве меньший id раньше

        SORTS[s](tasks, SortField::PRIORITY, false);
        CHECK(ids(tasks) == std::vector<int>{2, 4, 5, 1, 3});

        SORTS[s](tasks, SortField::DEADLINE, true);
        CHECK(ids(tasks) == std::vector<int>{5, 1, 3, 4, 2});

        SORTS[s](tasks, SortField::DEADLINE, false);
        CHECK(ids(tasks) == std::vector<int>{2, 4, 1, 3, 5});

        SORTS[s](tasks, SortField::NAME, true);
        CHECK(ids(tasks) == std::vector<int>{3, 5, 2, 4, 1});

        SORTS[s](tasks, SortField::NAME, false);
        CHECK(ids(tasks) == std::vector<int>{1, 4, 2, 5, 3});
    }
}

TEST_CASE("Algorithms: sorting edge cases")
{
    for (int s = 0; s < 3; s++)
    {
        CAPTURE(SORT_NAMES[s]);

        std::vector<Task> empty;
        SORTS[s](empty, SortField::NAME, true);
        CHECK(empty.empty());

        std::vector<Task> single{makeTask(1, "Only", 5, "2026-12-01")};
        SORTS[s](single, SortField::PRIORITY, false);
        CHECK(ids(single) == std::vector<int>{1});

        // уже упорядоченный и обратный массивы - худшие случаи для наивной быстрой сортировки
        std::vector<Task> sorted;
        std::vector<Task> reversed;
        for (int i = 1; i <= 200; i++)
        {
            sorted.push_back(makeTask(i, "t", (i - 1) / 20 + 1, "2026-12-01"));
            reversed.insert(reversed.begin(), sorted.back());
        }
        SORTS[s](sorted, SortField::PRIORITY, true);
        SORTS[s](reversed, SortField::PRIORITY, true);
        CHECK(ids(sorted) == ids(reversed));
        CHECK(sorted.front().id == 1);
        CHECK(sorted.back().id == 200);
    }
}

TEST_CASE("Algorithms: all three sorts agree on random data")
{
    const std::vector<Task> source = randomTasks(500);
    const SortField fields[] = {SortField::PRIORITY, SortField::DEADLINE, SortField::NAME};

    for (SortField field : fields)
    {
        for (int dir = 0; dir < 2; dir++)
        {
            bool ascending = dir == 0;
            std::vector<Task> quick = source;
            std::vector<Task> merge = source;
            std::vector<Task> insertion = source;
            Algorithms::quickSort(quick, field, ascending);
            Algorithms::mergeSort(merge, field, ascending);
            Algorithms::insertionSort(insertion, field, ascending);

            CHECK(ids(quick) == ids(merge));
            CHECK(ids(quick) == ids(insertion));
            CHECK(quick.size() == source.size());
        }
    }
}
