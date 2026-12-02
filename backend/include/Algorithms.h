#pragma once

#include "Task.h"
#include <optional>
#include <string>
#include <vector>

enum class SortField
{
    PRIORITY,
    DEADLINE,
    NAME
};

enum class SortMethod
{
    QUICK,
    MERGE,
    INSERTION
};

struct TaskFilter
{
    std::optional<bool> status;
    std::optional<int> minPriority;
    std::optional<int> maxPriority;
    std::optional<std::string> deadlineFrom;
    std::optional<std::string> deadlineTo;
    std::optional<std::string> tag;
};

struct BSTNode
{
    Task data;
    BSTNode *left = nullptr;
    BSTNode *right = nullptr;

    explicit BSTNode(const Task &task) : data(task)
    {
    }
};

class Algorithms
{
  public:
    static void quickSort(std::vector<Task> &arr, SortField field, bool ascending = true);
    static void mergeSort(std::vector<Task> &arr, SortField field, bool ascending = true);
    static void insertionSort(std::vector<Task> &arr, SortField field, bool ascending = true);

    static std::vector<Task> linearSearchByWord(const std::vector<Task> &arr, const std::string &word);
    static int binarySearchById(const std::vector<Task> &sortedArr, int id);
    static std::vector<Task> filterTasks(const std::vector<Task> &arr, const TaskFilter &filter);

    static std::vector<Task> getTopNBySort(std::vector<Task> arr, int n);
    static std::vector<Task> getTopNByBST(const std::vector<Task> &arr, int n);
};