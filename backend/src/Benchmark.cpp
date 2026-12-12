#include "Benchmark.h"

#include "Algorithms.h"
#include "Task.h"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace
{
constexpr int SEED = 42;
constexpr int TOP_N = 10;
constexpr int INSERTION_SORT_MAX_SIZE = 5000;
constexpr int LINEAR_SEARCH_RUNS = 5;
constexpr int BINARY_SEARCH_ITERATIONS = 1000;

constexpr int MIN_PRIORITY = 1;
constexpr int MAX_PRIORITY = 10;

double rawMicros(std::chrono::steady_clock::duration elapsed)
{
    return std::chrono::duration<double, std::micro>(elapsed).count();
}

// Округление до 0.001 us, чтобы в JSON не было хвостов вида 12.400000000000002
double roundMicros(double value)
{
    return std::round(value * 1000.0) / 1000.0;
}

std::string formatDate(int year, int month, int day)
{
    std::string result = std::to_string(year) + "-";
    result += (month < 10 ? "0" : "") + std::to_string(month) + "-";
    result += (day < 10 ? "0" : "") + std::to_string(day);
    return result;
}

std::vector<Task> generateTasks(int size, std::mt19937 &gen)
{
    static const char *const VERBS[] = {"Fix", "Review", "Deploy", "Write", "Test", "Update", "Refactor", "Design"};
    static const char *const NOUNS[] = {"backend", "frontend", "database", "api",
                                        "service", "module",   "report",   "query"};
    static const char *const TAG_POOL[] = {"backend", "frontend", "urgent", "bug", "docs", "test"};

    const int verbCount = static_cast<int>(sizeof(VERBS) / sizeof(VERBS[0]));
    const int nounCount = static_cast<int>(sizeof(NOUNS) / sizeof(NOUNS[0]));
    const int tagCount = static_cast<int>(sizeof(TAG_POOL) / sizeof(TAG_POOL[0]));

    std::uniform_int_distribution<int> verbDist(0, verbCount - 1);
    std::uniform_int_distribution<int> nounDist(0, nounCount - 1);
    std::uniform_int_distribution<int> priorityDist(MIN_PRIORITY, MAX_PRIORITY);
    std::uniform_int_distribution<int> statusDist(0, 1);
    std::uniform_int_distribution<int> yearDist(2025, 2027);
    std::uniform_int_distribution<int> monthDist(1, 12);
    std::uniform_int_distribution<int> dayDist(1, 28);
    std::uniform_int_distribution<int> tagIndexDist(0, tagCount - 1);
    std::uniform_int_distribution<int> tagsPerTaskDist(1, 3);

    std::vector<Task> tasks;
    tasks.reserve(static_cast<std::size_t>(size));

    for (int id = 1; id <= size; ++id)
    {
        Task task;
        task.id = id;
        task.name = std::string(VERBS[verbDist(gen)]) + " " + NOUNS[nounDist(gen)] + " " + std::to_string(id);
        task.priority = priorityDist(gen);
        task.status = statusDist(gen) == 1;
        task.deadline = formatDate(yearDist(gen), monthDist(gen), dayDist(gen));

        const int tagsPerTask = tagsPerTaskDist(gen);
        for (int k = 0; k < tagsPerTask; ++k)
        {
            task.tags.push_back(TAG_POOL[tagIndexDist(gen)]);
        }

        tasks.push_back(std::move(task));
    }
    return tasks;
}

// Фишер-Йейтс вручную: std::shuffle запрещён ТЗ
void shuffleManual(std::vector<Task> &tasks, std::mt19937 &gen)
{
    for (std::size_t i = tasks.size(); i > 1; --i)
    {
        std::uniform_int_distribution<std::size_t> dist(0, i - 1);
        const std::size_t j = dist(gen);
        std::swap(tasks[i - 1], tasks[j]);
    }
}

double measureSort(const std::vector<Task> &source, SortMethod method)
{
    volatile long long sink = 0;
    std::vector<Task> copy = source; // копия ДО таймера, чтобы не искажать замер

    const auto start = std::chrono::steady_clock::now();
    if (method == SortMethod::QUICK)
    {
        Algorithms::quickSort(copy, SortField::PRIORITY);
    }
    else if (method == SortMethod::MERGE)
    {
        Algorithms::mergeSort(copy, SortField::PRIORITY);
    }
    else
    {
        Algorithms::insertionSort(copy, SortField::PRIORITY);
    }
    const auto end = std::chrono::steady_clock::now();

    sink += static_cast<long long>(copy.size());
    const long long guard = sink;
    (void)guard;
    return rawMicros(end - start);
}

double measureBinarySearch(const std::vector<Task> &sortedById, int size, std::mt19937 &gen)
{
    volatile long long sink = 0;
    std::uniform_int_distribution<int> targetDist(1, size);
    std::vector<int> targets(static_cast<std::size_t>(BINARY_SEARCH_ITERATIONS));
    for (std::size_t i = 0; i < targets.size(); ++i)
    {
        targets[i] = targetDist(gen);
    }

    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < targets.size(); ++i)
    {
        sink += Algorithms::binarySearchById(sortedById, targets[i]);
    }
    const auto end = std::chrono::steady_clock::now();

    const long long guard = sink;
    (void)guard;
    return rawMicros(end - start) / static_cast<double>(BINARY_SEARCH_ITERATIONS);
}

double measureLinearSearch(const std::vector<Task> &tasks)
{
    volatile long long sink = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int run = 0; run < LINEAR_SEARCH_RUNS; ++run)
    {
        const std::vector<Task> found = Algorithms::linearSearchByWord(tasks, "backend");
        sink += static_cast<long long>(found.size());
    }
    const auto end = std::chrono::steady_clock::now();

    const long long guard = sink;
    (void)guard;
    return rawMicros(end - start) / static_cast<double>(LINEAR_SEARCH_RUNS);
}

double measureTopNBySort(const std::vector<Task> &tasks)
{
    volatile long long sink = 0;
    const auto start = std::chrono::steady_clock::now();
    const std::vector<Task> top = Algorithms::getTopNBySort(tasks, TOP_N);
    const auto end = std::chrono::steady_clock::now();

    sink += static_cast<long long>(top.size());
    const long long guard = sink;
    (void)guard;
    return rawMicros(end - start);
}

double measureTopNByBST(const std::vector<Task> &tasks)
{
    volatile long long sink = 0;
    const auto start = std::chrono::steady_clock::now();
    const std::vector<Task> top = Algorithms::getTopNByBST(tasks, TOP_N);
    const auto end = std::chrono::steady_clock::now();

    sink += static_cast<long long>(top.size());
    const long long guard = sink;
    (void)guard;
    return rawMicros(end - start);
}
} // namespace

nlohmann::json Benchmark::runAllBenchmarks()
{
    const int sizes[] = {100, 500, 1000, 5000, 10000, 50000};
    const std::size_t sizeCount = sizeof(sizes) / sizeof(sizes[0]);

    std::mt19937 gen(SEED);

    nlohmann::json report;
    report["meta"] = {{"unit", "us"},
                      {"topN", TOP_N},
                      {"seed", SEED},
                      {"sortField", "priority"},
                      {"insertionSortMaxSize", INSERTION_SORT_MAX_SIZE},
                      {"searchIterations", {{"linear", LINEAR_SEARCH_RUNS}, {"binary", BINARY_SEARCH_ITERATIONS}}},
                      {"note", "insertionSort skipped for size > 5000 due to O(n^2) complexity"}};

    nlohmann::json sizesJson = nlohmann::json::array();
    for (std::size_t i = 0; i < sizeCount; ++i)
    {
        sizesJson.push_back(sizes[i]);
    }
    report["sizes"] = sizesJson;

    nlohmann::json results = nlohmann::json::array();
    for (std::size_t i = 0; i < sizeCount; ++i)
    {
        const int size = sizes[i];
        const std::vector<Task> tasksSortedById = generateTasks(size, gen);
        std::vector<Task> tasksShuffled = tasksSortedById;
        shuffleManual(tasksShuffled, gen);

        nlohmann::json item;
        item["size"] = size;

        item["sorting"]["quickSort"] = roundMicros(measureSort(tasksShuffled, SortMethod::QUICK));
        item["sorting"]["mergeSort"] = roundMicros(measureSort(tasksShuffled, SortMethod::MERGE));
        if (size <= INSERTION_SORT_MAX_SIZE)
        {
            item["sorting"]["insertionSort"] = roundMicros(measureSort(tasksShuffled, SortMethod::INSERTION));
        }
        else
        {
            item["sorting"]["insertionSort"] = nullptr;
        }

        item["searching"]["linearSearch"] = roundMicros(measureLinearSearch(tasksShuffled));
        item["searching"]["binarySearch"] = roundMicros(measureBinarySearch(tasksSortedById, size, gen));

        item["topN"]["bySort"] = roundMicros(measureTopNBySort(tasksShuffled));
        item["topN"]["byBST"] = roundMicros(measureTopNByBST(tasksShuffled));

        results.push_back(item);
    }
    report["results"] = results;

    report["complexity"] = {{"quickSort", "O(n log n) avg, O(n^2) worst"},
                            {"mergeSort", "O(n log n)"},
                            {"insertionSort", "O(n^2) avg/worst, O(n) best"},
                            {"linearSearch", "O(n)"},
                            {"binarySearch", "O(log n)"},
                            {"topNBySort", "O(n log n)"},
                            {"topNByBST", "O(n log n) avg build + O(N) extract, O(n^2) worst"}};

    return report;
}