#include "Benchmark.h"
#include "Algorithms.h"
#include "Task.h"
#include <chrono>
#include <random>
#include <vector>

namespace
{
using Clock = std::chrono::high_resolution_clock;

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

std::vector<Task> generateTasks(int count, std::mt19937 &gen)
{
    std::uniform_int_distribution<int> priorityDist(1, 10);
    std::uniform_int_distribution<int> dayDist(1, 28);
    std::uniform_int_distribution<int> letterDist(0, 25);

    std::vector<Task> tasks;
    tasks.reserve(count);
    for (int i = 1; i <= count; ++i)
    {
        std::string name;
        for (int k = 0; k < 8; ++k)
            name += static_cast<char>('a' + letterDist(gen));
        int d = dayDist(gen);
        std::string deadline = std::string("2026-12-") + (d < 10 ? "0" : "") + std::to_string(d);
        tasks.push_back(makeTask(i, name, priorityDist(gen), deadline));
    }
    return tasks;
}

template <typename Func>
long long measure(Func &&func)
{
    auto start = Clock::now();
    func();
    auto end = Clock::now();
    return std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
}

long long runSortBenchmark(std::vector<Task> tasks, SortField field, bool ascending)
{
    return measure([&] { Algorithms::quickSort(tasks, field, ascending); });
}

long long runMergeSortBenchmark(std::vector<Task> tasks, SortField field, bool ascending)
{
    return measure([&] { Algorithms::mergeSort(tasks, field, ascending); });
}

long long runInsertionSortBenchmark(std::vector<Task> tasks, SortField field, bool ascending)
{
    return measure([&] { Algorithms::insertionSort(tasks, field, ascending); });
}

long long runLinearSearchBenchmark(const std::vector<Task> &tasks, const std::string &word)
{
    return measure([&] { Algorithms::linearSearchByWord(tasks, word); });
}

long long runBinarySearchBenchmark(const std::vector<Task> &tasks, int id)
{
    return measure([&] { Algorithms::binarySearchById(tasks, id); });
}

long long runTopNSortBenchmark(std::vector<Task> tasks, int n)
{
    return measure([&] { Algorithms::getTopNBySort(std::move(tasks), n); });
}

long long runTopNBSTBenchmark(const std::vector<Task> &tasks, int n)
{
    return measure([&] { Algorithms::getTopNByBST(tasks, n); });
}
} // namespace

nlohmann::json Benchmark::runAllBenchmarks()
{
    const std::vector<int> sizes = {100, 500, 1000, 5000, 10000, 50000};
    const std::vector<int> insertionSortSizes = {100, 500, 1000, 5000};
    nlohmann::json results = nlohmann::json::array();

    for (int size : sizes)
    {
        std::mt19937 gen(42);
        auto tasks = generateTasks(size, gen);

        std::vector<Task> tasksById = tasks;
        Algorithms::quickSort(tasksById, SortField::PRIORITY, true);

        std::string searchWord = "test";
        int searchId = size / 2;
        int topN = std::min(10, size / 10);

        nlohmann::json entry;
        entry["size"] = size;

        entry["quickSort_priority_us"] = runSortBenchmark(tasks, SortField::PRIORITY, true);
        entry["mergeSort_priority_us"] = runMergeSortBenchmark(tasks, SortField::PRIORITY, true);

        if (std::find(insertionSortSizes.begin(), insertionSortSizes.end(), size) != insertionSortSizes.end())
        {
            entry["insertionSort_priority_us"] = runInsertionSortBenchmark(tasks, SortField::PRIORITY, true);
        }
        else
        {
            entry["insertionSort_priority_us"] = nullptr;
        }

        entry["linearSearch_us"] = runLinearSearchBenchmark(tasks, searchWord);
        entry["binarySearch_us"] = runBinarySearchBenchmark(tasksById, searchId);

        entry["topN_sort_us"] = runTopNSortBenchmark(tasks, topN);
        entry["topN_bst_us"] = runTopNBSTBenchmark(tasks, topN);

        results.push_back(entry);
    }

    return {{"sizes", sizes}, {"results", results}};
}