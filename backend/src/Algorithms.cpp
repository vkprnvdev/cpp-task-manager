#include "Algorithms.h"

void Algorithms::quickSort(std::vector<Task> & /*arr*/, SortField /*field*/, bool /*ascending*/)
{
    // TODO (Роль 2): Реализация QuickSort
}

void Algorithms::mergeSort(std::vector<Task> & /*arr*/, SortField /*field*/, bool /*ascending*/)
{
    // TODO (Роль 2): Реализация MergeSort
}

void Algorithms::insertionSort(std::vector<Task> & /*arr*/, SortField /*field*/, bool /*ascending*/)
{
    // TODO (Роль 2): Реализация InsertionSort
}

std::vector<Task> Algorithms::linearSearchByWord(const std::vector<Task> & /*arr*/, const std::string & /*word*/)
{
    // TODO (Роль 2): Линейный поиск по подстроке в name
    return {};
}

int Algorithms::binarySearchById(const std::vector<Task> & /*sortedArr*/, int /*id*/)
{
    // TODO (Роль 2): Бинарный поиск по отсортированному по ID массиву
    return -1;
}

std::vector<Task> Algorithms::filterTasks(const std::vector<Task> & /*arr*/, const TaskFilter & /*filter*/)
{
    // TODO (Роль 2): Комбинационная фильтрация
    return {};
}

std::vector<Task> Algorithms::getTopNBySort(std::vector<Task> /*arr*/, int /*n*/)
{
    // TODO (Роль 2): Выборка N задач через полную сортировку
    return {};
}

std::vector<Task> Algorithms::getTopNByBST(const std::vector<Task> & /*arr*/, int /*n*/)
{
    // TODO (Роль 2): Построение BST по priority и обратный in-order обход
    return {};
}