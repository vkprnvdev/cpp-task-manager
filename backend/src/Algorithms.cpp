#include "Algorithms.h"

#include <cstddef>
#include <utility>

namespace
{
// <0, если у a значение поля меньше, 0 при равенстве, >0, если больше
int compareByField(const Task &a, const Task &b, SortField field)
{
    if (field == SortField::PRIORITY)
    {
        return a.priority - b.priority;
    }
    if (field == SortField::DEADLINE)
    {
        // YYYY-MM-DD: строковое сравнение совпадает с хронологическим
        return a.deadline.compare(b.deadline);
    }
    return a.name.compare(b.name);
}

// Порядок для quickSort/mergeSort/insertionSort. При равном поле решает id,
// чтобы все три сортировки давали один и тот же результат (на этом держатся тесты и сверка в бенчмарке)
struct FieldOrder
{
    SortField field;
    bool ascending;

    bool operator()(const Task &a, const Task &b) const
    {
        int cmp = compareByField(a, b, field);
        if (cmp != 0)
        {
            return ascending ? cmp < 0 : cmp > 0;
        }
        return a.id < b.id;
    }
};

//------------------------------------------------------------
// Быстрая сортировка, схема Хоара, опорный элемент - средний.
// Средний опорный не даёт O(n^2) на уже упорядоченном массиве.
//------------------------------------------------------------
template <typename Before> void quickSortRange(std::vector<Task> &arr, int left, int right, const Before &before)
{
    int i = left;
    int j = right;
    Task pivot = arr[left + (right - left) / 2];
    while (i <= j)
    {
        while (before(arr[i], pivot))
        {
            i++;
        }
        while (before(pivot, arr[j]))
        {
            j--;
        }
        if (i <= j)
        {
            std::swap(arr[i], arr[j]);
            i++;
            j--;
        }
    }
    if (left < j)
    {
        quickSortRange(arr, left, j, before);
    }
    if (i < right)
    {
        quickSortRange(arr, i, right, before);
    }
}

//------------------------------------------------------------
// Сортировка слиянием: половины сортируются рекурсивно и сливаются через буфер.
//------------------------------------------------------------

// слияние упорядоченных частей arr[left..mid] и arr[mid+1..right]
template <typename Before>
void mergeParts(std::vector<Task> &arr, std::vector<Task> &buffer, int left, int mid, int right, const Before &before)
{
    int i = left;
    int j = mid + 1;
    int k = left;
    while (i <= mid && j <= right)
    {
        // при равенстве берём из левой части - так сортировка устойчива
        if (before(arr[j], arr[i]))
        {
            buffer[k] = std::move(arr[j]);
            j++;
        }
        else
        {
            buffer[k] = std::move(arr[i]);
            i++;
        }
        k++;
    }
    while (i <= mid)
    {
        buffer[k] = std::move(arr[i]);
        i++;
        k++;
    }
    while (j <= right)
    {
        buffer[k] = std::move(arr[j]);
        j++;
        k++;
    }
    for (k = left; k <= right; k++)
    {
        arr[k] = std::move(buffer[k]);
    }
}

template <typename Before>
void mergeSortRange(std::vector<Task> &arr, std::vector<Task> &buffer, int left, int right, const Before &before)
{
    if (left >= right)
    {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSortRange(arr, buffer, left, mid, before);
    mergeSortRange(arr, buffer, mid + 1, right, before);
    mergeParts(arr, buffer, left, mid, right, before);
}

//------------------------------------------------------------
// Сортировка вставками: arr[i] вставляется в упорядоченную часть arr[0..i-1],
// элементы, которые должны стоять после него, сдвигаются вправо.
//------------------------------------------------------------
template <typename Before> void insertionSortAll(std::vector<Task> &arr, const Before &before)
{
    for (std::size_t i = 1; i < arr.size(); i++)
    {
        Task key = std::move(arr[i]);
        std::size_t j = i;
        while (j > 0 && before(key, arr[j - 1]))
        {
            arr[j] = std::move(arr[j - 1]);
            j--;
        }
        arr[j] = std::move(key);
    }
}

int lastIndex(const std::vector<Task> &arr)
{
    return static_cast<int>(arr.size()) - 1;
}

} // namespace

void Algorithms::quickSort(std::vector<Task> &arr, SortField field, bool ascending)
{
    if (arr.size() < 2)
    {
        return;
    }
    quickSortRange(arr, 0, lastIndex(arr), FieldOrder{field, ascending});
}

void Algorithms::mergeSort(std::vector<Task> &arr, SortField field, bool ascending)
{
    if (arr.size() < 2)
    {
        return;
    }
    std::vector<Task> buffer(arr.size());
    mergeSortRange(arr, buffer, 0, lastIndex(arr), FieldOrder{field, ascending});
}

void Algorithms::insertionSort(std::vector<Task> &arr, SortField field, bool ascending)
{
    insertionSortAll(arr, FieldOrder{field, ascending});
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
