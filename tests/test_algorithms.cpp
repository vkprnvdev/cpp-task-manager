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

TEST_CASE("Algorithms: linearSearchByWord")
{
    std::vector<Task> tasks{
        makeTask(1, "Написать отчёт по проекту", 5, "2026-12-10"),
        makeTask(2, "ОТЧЁТ для кафедры", 5, "2026-12-10"),
        makeTask(3, "Fix Server bug", 5, "2026-12-10"),
        makeTask(4, "Ёлка", 5, "2026-12-10"),
        makeTask(5, "Сервер", 5, "2026-12-10"),
    };

    CHECK(ids(Algorithms::linearSearchByWord(tasks, "отчёт")) == std::vector<int>{1, 2});
    CHECK(ids(Algorithms::linearSearchByWord(tasks, "server")) == std::vector<int>{3});
    CHECK(ids(Algorithms::linearSearchByWord(tasks, "ЁЛ")) == std::vector<int>{4});
    CHECK(ids(Algorithms::linearSearchByWord(tasks, "серв")) == std::vector<int>{5});
    CHECK(ids(Algorithms::linearSearchByWord(tasks, "ект")) == std::vector<int>{1}); // подстрока в середине слова
    CHECK(Algorithms::linearSearchByWord(tasks, "deploy").empty());
    CHECK(Algorithms::linearSearchByWord(tasks, "очень длинное слово, которого нет").empty());
    CHECK(Algorithms::linearSearchByWord(tasks, "").size() == tasks.size());
    CHECK(Algorithms::linearSearchByWord({}, "x").empty());
}

TEST_CASE("Algorithms: binarySearchById")
{
    std::vector<Task> tasks;
    for (int id = 2; id <= 20; id += 2)
    {
        tasks.push_back(makeTask(id, "t", 5, "2026-12-10"));
    }

    CHECK(Algorithms::binarySearchById(tasks, 2) == 0);
    CHECK(Algorithms::binarySearchById(tasks, 10) == 4);
    CHECK(Algorithms::binarySearchById(tasks, 20) == 9);
    CHECK(Algorithms::binarySearchById(tasks, 1) == -1);
    CHECK(Algorithms::binarySearchById(tasks, 7) == -1);
    CHECK(Algorithms::binarySearchById(tasks, 21) == -1);
    CHECK(Algorithms::binarySearchById({}, 1) == -1);

    // каждый id из большого массива находится на своём месте
    std::vector<Task> big = randomTasks(1000); // id идут 1..1000 по возрастанию
    bool allFound = true;
    for (int i = 0; i < 1000; i++)
    {
        if (Algorithms::binarySearchById(big, big[i].id) != i)
        {
            allFound = false;
        }
    }
    CHECK(allFound);
}

TEST_CASE("Algorithms: filterTasks")
{
    std::vector<Task> tasks{
        makeTask(1, "a", 9, "2026-12-05", false, {"backend"}),
        makeTask(2, "b", 3, "2026-12-15", true, {"frontend"}),
        makeTask(3, "c", 6, "2026-12-25", false, {"backend", "tests"}),
        makeTask(4, "d", 1, "2027-01-10", true, {}),
    };

    TaskFilter none;
    CHECK(ids(Algorithms::filterTasks(tasks, none)) == std::vector<int>{1, 2, 3, 4});

    TaskFilter done;
    done.status = true;
    CHECK(ids(Algorithms::filterTasks(tasks, done)) == std::vector<int>{2, 4});

    TaskFilter active;
    active.status = false; // false - тоже заданное условие, а не "фильтра нет"
    CHECK(ids(Algorithms::filterTasks(tasks, active)) == std::vector<int>{1, 3});

    TaskFilter priorityRange;
    priorityRange.minPriority = 3;
    priorityRange.maxPriority = 6;
    CHECK(ids(Algorithms::filterTasks(tasks, priorityRange)) == std::vector<int>{2, 3}); // границы включаются

    TaskFilter december;
    december.deadlineFrom = "2026-12-05";
    december.deadlineTo = "2026-12-31";
    CHECK(ids(Algorithms::filterTasks(tasks, december)) == std::vector<int>{1, 2, 3});

    TaskFilter tag;
    tag.tag = "backend";
    CHECK(ids(Algorithms::filterTasks(tasks, tag)) == std::vector<int>{1, 3});

    TaskFilter combined;
    combined.status = false;
    combined.minPriority = 7;
    combined.tag = "backend";
    CHECK(ids(Algorithms::filterTasks(tasks, combined)) == std::vector<int>{1});

    TaskFilter nothing;
    nothing.tag = "design";
    CHECK(Algorithms::filterTasks(tasks, nothing).empty());
}

TEST_CASE("Algorithms: Top-N by sort and by BST")
{
    std::vector<Task> tasks{
        makeTask(1, "a", 5, "2026-12-10"), makeTask(2, "b", 10, "2026-12-20"), makeTask(3, "c", 10, "2026-12-05"),
        makeTask(4, "d", 1, "2026-12-01"), makeTask(5, "e", 7, "2026-12-07"),
    };

    // 10 (раньше дедлайн - выше), затем 10, 7, 5
    CHECK(ids(Algorithms::getTopNBySort(tasks, 4)) == std::vector<int>{3, 2, 5, 1});
    CHECK(ids(Algorithms::getTopNByBST(tasks, 4)) == std::vector<int>{3, 2, 5, 1});

    CHECK(Algorithms::getTopNBySort(tasks, 0).empty());
    CHECK(Algorithms::getTopNByBST(tasks, 0).empty());
    CHECK(Algorithms::getTopNBySort(tasks, -3).empty());
    CHECK(Algorithms::getTopNByBST(tasks, -3).empty());
    CHECK(Algorithms::getTopNBySort(tasks, 100).size() == 5);
    CHECK(Algorithms::getTopNByBST(tasks, 100).size() == 5);
    CHECK(Algorithms::getTopNBySort({}, 3).empty());
    CHECK(Algorithms::getTopNByBST({}, 3).empty());

    // исходный список не меняется
    CHECK(ids(tasks) == std::vector<int>{1, 2, 3, 4, 5});
}

TEST_CASE("Algorithms: Top-N methods agree on random data")
{
    const std::vector<Task> source = randomTasks(2000);
    const int sizes[] = {1, 10, 100, 2000};
    for (int n : sizes)
    {
        CAPTURE(n);
        CHECK(ids(Algorithms::getTopNBySort(source, n)) == ids(Algorithms::getTopNByBST(source, n)));
    }
}

TEST_CASE("Algorithms: Top-N by BST when all keys are equal")
{
    // одинаковые приоритет и дедлайн: дерево вырождается в цепочку, порядок решает id
    std::vector<Task> tasks;
    for (int i = 3000; i >= 1; i--)
    {
        tasks.push_back(makeTask(i, "same", 5, "2026-12-10"));
    }
    std::vector<Task> top = Algorithms::getTopNByBST(tasks, 3);
    CHECK(ids(top) == std::vector<int>{1, 2, 3});
}
