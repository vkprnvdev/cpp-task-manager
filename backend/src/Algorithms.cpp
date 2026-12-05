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

// Порядок для Top-N: выше приоритет, при равенстве раньше дедлайн, затем меньший id.
// Совпадает с порядком в DependencyGraph::buildRecommendationOrder
struct ImportanceOrder
{
    bool operator()(const Task &a, const Task &b) const
    {
        if (a.priority != b.priority)
        {
            return a.priority > b.priority;
        }
        if (a.deadline != b.deadline)
        {
            return a.deadline < b.deadline;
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

//------------------------------------------------------------
// Поиск по слову
//------------------------------------------------------------

// Нижний регистр для латиницы и кириллицы в UTF-8, чтобы "Отчёт" находился по слову "отчёт".
// Русская заглавная - это пара байт D0 90..D0 AF (А..Я) или D0 81 (Ё)
std::string toLowerRu(const std::string &text)
{
    std::string result = text;
    for (std::size_t i = 0; i < result.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(result[i]);
        if (c >= 'A' && c <= 'Z')
        {
            result[i] = static_cast<char>(c - 'A' + 'a');
        }
        else if (c == 0xD0 && i + 1 < result.size())
        {
            unsigned char next = static_cast<unsigned char>(result[i + 1]);
            if (next >= 0x90 && next <= 0x9F) // А..П -> а..п (D0 B0..D0 BF)
            {
                result[i + 1] = static_cast<char>(next + 0x20);
            }
            else if (next >= 0xA0 && next <= 0xAF) // Р..Я -> р..я (D1 80..D1 8F)
            {
                result[i] = static_cast<char>(0xD1);
                result[i + 1] = static_cast<char>(next - 0x20);
            }
            else if (next == 0x81) // Ё -> ё (D1 91)
            {
                result[i] = static_cast<char>(0xD1);
                result[i + 1] = static_cast<char>(0x91);
            }
        }
    }
    return result;
}

// Прямой поиск подстроки: пробуем каждую позицию text, пока pattern не совпадёт целиком
bool containsSubstring(const std::string &text, const std::string &pattern)
{
    if (pattern.size() > text.size())
    {
        return false;
    }
    std::size_t lastStart = text.size() - pattern.size();
    for (std::size_t i = 0; i <= lastStart; i++)
    {
        std::size_t j = 0;
        while (j < pattern.size() && text[i + j] == pattern[j])
        {
            j++;
        }
        if (j == pattern.size())
        {
            return true;
        }
    }
    return false;
}

//------------------------------------------------------------
// Фильтрация
//------------------------------------------------------------

bool hasTag(const Task &task, const std::string &tag)
{
    for (const std::string &current : task.tags)
    {
        if (current == tag)
        {
            return true;
        }
    }
    return false;
}

// Незаданное условие фильтра не ограничивает; заданные проверяются все сразу (логическое И)
bool matchesFilter(const Task &task, const TaskFilter &filter)
{
    if (filter.status.has_value() && task.status != filter.status.value())
    {
        return false;
    }
    if (filter.minPriority.has_value() && task.priority < filter.minPriority.value())
    {
        return false;
    }
    if (filter.maxPriority.has_value() && task.priority > filter.maxPriority.value())
    {
        return false;
    }
    if (filter.deadlineFrom.has_value() && task.deadline < filter.deadlineFrom.value())
    {
        return false;
    }
    if (filter.deadlineTo.has_value() && task.deadline > filter.deadlineTo.value())
    {
        return false;
    }
    if (filter.tag.has_value() && !hasTag(task, filter.tag.value()))
    {
        return false;
    }
    return true;
}

//------------------------------------------------------------
// BST для Top-N. Справа от узла - более важные задачи (ImportanceOrder),
// поэтому обратный обход (правое поддерево, узел, левое) идёт от самой важной.
// Дерево не балансируется: на одинаковых приоритете и дедлайне оно вытягивается в цепочку,
// поэтому вставка, обход и удаление сделаны циклами - рекурсия на 50000 узлах переполнила бы стек.
//------------------------------------------------------------

void insertNode(BSTNode *&root, const Task &task)
{
    ImportanceOrder moreImportant;
    BSTNode *parent = nullptr;
    BSTNode *current = root;
    bool goRight = false;
    while (current != nullptr)
    {
        parent = current;
        goRight = moreImportant(task, current->data);
        current = goRight ? current->right : current->left;
    }

    BSTNode *node = new BSTNode(task);
    if (parent == nullptr)
    {
        root = node;
    }
    else if (goRight)
    {
        parent->right = node;
    }
    else
    {
        parent->left = node;
    }
}

void collectTopN(BSTNode *root, std::size_t limit, std::vector<Task> &result)
{
    std::vector<BSTNode *> stack;
    BSTNode *current = root;
    while ((current != nullptr || !stack.empty()) && result.size() < limit)
    {
        while (current != nullptr)
        {
            stack.push_back(current);
            current = current->right;
        }
        current = stack.back();
        stack.pop_back();
        result.push_back(current->data);
        current = current->left;
    }
}

void freeTree(BSTNode *root)
{
    std::vector<BSTNode *> stack;
    if (root != nullptr)
    {
        stack.push_back(root);
    }
    while (!stack.empty())
    {
        BSTNode *node = stack.back();
        stack.pop_back();
        if (node->left != nullptr)
        {
            stack.push_back(node->left);
        }
        if (node->right != nullptr)
        {
            stack.push_back(node->right);
        }
        delete node;
    }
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

// Пустое слово содержится в любом названии, поэтому возвращаются все задачи
std::vector<Task> Algorithms::linearSearchByWord(const std::vector<Task> &arr, const std::string &word)
{
    std::vector<Task> result;
    std::string pattern = toLowerRu(word);
    for (const Task &task : arr)
    {
        if (containsSubstring(toLowerRu(task.name), pattern))
        {
            result.push_back(task);
        }
    }
    return result;
}

// Массив должен быть упорядочен по id по возрастанию. Возвращает индекс или -1
int Algorithms::binarySearchById(const std::vector<Task> &sortedArr, int id)
{
    int left = 0;
    int right = lastIndex(sortedArr);
    while (left <= right)
    {
        int mid = left + (right - left) / 2;
        if (sortedArr[mid].id == id)
        {
            return mid;
        }
        if (sortedArr[mid].id < id)
        {
            left = mid + 1;
        }
        else
        {
            right = mid - 1;
        }
    }
    return -1;
}

std::vector<Task> Algorithms::filterTasks(const std::vector<Task> &arr, const TaskFilter &filter)
{
    std::vector<Task> result;
    for (const Task &task : arr)
    {
        if (matchesFilter(task, filter))
        {
            result.push_back(task);
        }
    }
    return result;
}

// arr передаётся по значению: сортируем копию, исходный список задач не меняется
std::vector<Task> Algorithms::getTopNBySort(std::vector<Task> arr, int n)
{
    if (n <= 0 || arr.empty())
    {
        return {};
    }
    quickSortRange(arr, 0, lastIndex(arr), ImportanceOrder{});
    if (static_cast<std::size_t>(n) < arr.size())
    {
        arr.resize(static_cast<std::size_t>(n));
    }
    return arr;
}

std::vector<Task> Algorithms::getTopNByBST(const std::vector<Task> &arr, int n)
{
    std::vector<Task> result;
    if (n <= 0 || arr.empty())
    {
        return result;
    }

    BSTNode *root = nullptr;
    try
    {
        for (const Task &task : arr)
        {
            insertNode(root, task);
        }
        collectTopN(root, static_cast<std::size_t>(n), result);
    }
    catch (...)
    {
        // если new не выделил память посреди построения, уже созданные узлы не должны утечь
        freeTree(root);
        throw;
    }
    freeTree(root);
    return result;
}
