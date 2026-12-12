#include "TaskManager.h"

#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <unordered_set>
#include <utility>

namespace
{
std::string trim(const std::string &input)
{
    std::size_t start = 0;
    while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start])))
    {
        ++start;
    }

    std::size_t end = input.size();
    while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1])))
    {
        --end;
    }

    return input.substr(start, end - start);
}

std::string toLowerAscii(const std::string &input)
{
    std::string result = input;
    for (std::size_t i = 0; i < result.size(); ++i)
    {
        unsigned char ch = static_cast<unsigned char>(result[i]);
        if (ch < 128)
        {
            result[i] = static_cast<char>(std::tolower(ch));
        }
    }
    return result;
}

bool isAsciiDigit(char ch)
{
    return ch >= '0' && ch <= '9';
}

bool parseStrictInt(const std::string &raw, int &outValue)
{
    std::string s = trim(raw);
    if (s.empty())
    {
        return false;
    }

    try
    {
        std::size_t pos = 0;
        int val = std::stoi(s, &pos);
        if (pos != s.size())
        {
            return false;
        }
        outValue = val;
        return true;
    }
    catch (const std::exception &)
    {
        return false;
    }
}

bool parseBoolField(const std::string &raw, bool &outValue)
{
    std::string s = toLowerAscii(trim(raw));
    if (s == "true" || s == "1" || s == "yes")
    {
        outValue = true;
        return true;
    }
    if (s == "false" || s == "0" || s == "no")
    {
        outValue = false;
        return true;
    }
    return false;
}

bool isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

bool isValidIsoDate(const std::string &date)
{
    if (date.size() != 10 || date[4] != '-' || date[7] != '-')
    {
        return false;
    }

    for (std::size_t i = 0; i < date.size(); ++i)
    {
        if (i == 4 || i == 7)
        {
            continue;
        }
        if (!isAsciiDigit(date[i]))
        {
            return false;
        }
    }

    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));

    if (year < 1900 || year > 9999)
    {
        return false;
    }
    if (month < 1 || month > 12)
    {
        return false;
    }

    int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    if (month == 2 && isLeapYear(year))
    {
        maxDay = 29;
    }

    return day >= 1 && day <= maxDay;
}

std::vector<std::string> normalizeTags(const std::vector<std::string> &rawTags)
{
    std::vector<std::string> cleaned;
    for (std::size_t i = 0; i < rawTags.size(); ++i)
    {
        std::string t = trim(rawTags[i]);
        if (!t.empty())
        {
            cleaned.push_back(t);
        }
    }
    return cleaned;
}

Task normalizeTask(const Task &task)
{
    Task normalized = task;
    normalized.name = trim(task.name);
    normalized.deadline = trim(task.deadline);
    normalized.tags = normalizeTags(task.tags);
    return normalized;
}

std::vector<std::string> splitTagsField(const std::string &rawField)
{
    std::vector<std::string> tags;
    std::string current;
    for (std::size_t i = 0; i < rawField.size(); ++i)
    {
        if (rawField[i] == ';')
        {
            std::string trimmed = trim(current);
            if (!trimmed.empty())
            {
                tags.push_back(trimmed);
            }
            current.clear();
        }
        else
        {
            current.push_back(rawField[i]);
        }
    }

    std::string trimmed = trim(current);
    if (!trimmed.empty())
    {
        tags.push_back(trimmed);
    }

    return tags;
}

std::string joinTagsField(const std::vector<std::string> &tags)
{
    std::string result;
    for (std::size_t i = 0; i < tags.size(); ++i)
    {
        if (i > 0)
        {
            result.push_back(';');
        }
        result += tags[i];
    }
    return result;
}

bool parseCsvLine(const std::string &line, std::vector<std::string> &outFields, std::string &errorMsg)
{
    outFields.clear();
    std::string field;
    bool inQuotes = false;
    bool justClosedQuote = false;

    for (std::size_t i = 0; i < line.size(); ++i)
    {
        char ch = line[i];

        if (inQuotes)
        {
            if (ch == '"')
            {
                if (i + 1 < line.size() && line[i + 1] == '"')
                {
                    field.push_back('"');
                    ++i;
                }
                else
                {
                    inQuotes = false;
                    justClosedQuote = true;
                }
            }
            else
            {
                field.push_back(ch);
            }
        }
        else
        {
            if (justClosedQuote)
            {
                if (ch == ',')
                {
                    outFields.push_back(field);
                    field.clear();
                    justClosedQuote = false;
                }
                else
                {
                    errorMsg = "Unexpected character after closing quote";
                    return false;
                }
            }
            else if (ch == '"')
            {
                if (field.empty())
                {
                    inQuotes = true;
                }
                else
                {
                    errorMsg = "Unexpected quote inside unquoted field";
                    return false;
                }
            }
            else if (ch == ',')
            {
                outFields.push_back(field);
                field.clear();
            }
            else
            {
                field.push_back(ch);
            }
        }
    }

    if (inQuotes)
    {
        errorMsg = "Unclosed quotation mark";
        return false;
    }

    outFields.push_back(field);
    return true;
}

std::string escapeCsvField(const std::string &value)
{
    bool needsQuotes = false;
    for (std::size_t i = 0; i < value.size(); ++i)
    {
        char ch = value[i];
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r')
        {
            needsQuotes = true;
            break;
        }
    }

    if (!needsQuotes)
    {
        return value;
    }

    std::string escaped = "\"";
    for (std::size_t i = 0; i < value.size(); ++i)
    {
        if (value[i] == '"')
        {
            escaped += "\"\"";
        }
        else
        {
            escaped.push_back(value[i]);
        }
    }
    escaped.push_back('"');
    return escaped;
}

bool parseJsonInt(const nlohmann::json &value, int &outValue)
{
    if (!value.is_number_integer())
    {
        return false;
    }

    if (value.is_number_unsigned())
    {
        const std::uint64_t uval = value.get<std::uint64_t>();
        if (uval > static_cast<std::uint64_t>(std::numeric_limits<int>::max()))
        {
            return false;
        }
        outValue = static_cast<int>(uval);
        return true;
    }

    const std::int64_t sval = value.get<std::int64_t>();
    if (sval < static_cast<std::int64_t>(std::numeric_limits<int>::min()) ||
        sval > static_cast<std::int64_t>(std::numeric_limits<int>::max()))
    {
        return false;
    }
    outValue = static_cast<int>(sval);
    return true;
}

bool isCsvHeaderRow(const std::vector<std::string> &fields)
{
    if (fields.size() != 5 && fields.size() != 6)
    {
        return false;
    }
    if (toLowerAscii(trim(fields[0])) != "id" || toLowerAscii(trim(fields[1])) != "name" ||
        toLowerAscii(trim(fields[2])) != "priority" || toLowerAscii(trim(fields[3])) != "status" ||
        toLowerAscii(trim(fields[4])) != "deadline")
    {
        return false;
    }
    if (fields.size() == 6 && toLowerAscii(trim(fields[5])) != "tags")
    {
        return false;
    }
    return true;
}

std::string stripUtf8Bom(const std::string &text)
{
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF)
    {
        return text.substr(3);
    }
    return text;
}
} // namespace

bool TaskManager::hasTaskWithId(int id) const
{
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            return true;
        }
    }
    return false;
}

void TaskManager::recalculateNextId()
{
    int maxId = 0;
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id > maxId)
        {
            maxId = tasks[i].id;
        }
    }
    if (maxId >= std::numeric_limits<int>::max())
    {
        nextId = std::numeric_limits<int>::max();
    }
    else
    {
        nextId = maxId + 1;
    }
}

bool TaskManager::validateTask(const Task &task, std::string &errorMsg) const
{
    if (task.id <= 0)
    {
        errorMsg = "Task ID must be a positive integer";
        return false;
    }

    if (trim(task.name).empty())
    {
        errorMsg = "Task name cannot be empty";
        return false;
    }

    for (std::size_t i = 0; i < task.name.size(); ++i)
    {
        if (task.name[i] == '\n' || task.name[i] == '\r')
        {
            errorMsg = "Task name cannot contain newline or carriage return characters";
            return false;
        }
    }

    if (task.priority < 1 || task.priority > 10)
    {
        errorMsg = "Task priority must be in range [1, 10]";
        return false;
    }

    std::string trimmedDeadline = trim(task.deadline);
    if (!isValidIsoDate(trimmedDeadline))
    {
        errorMsg = "Task deadline must be a valid calendar date in YYYY-MM-DD format";
        return false;
    }

    for (std::size_t i = 0; i < task.tags.size(); ++i)
    {
        const std::string &tag = task.tags[i];
        for (std::size_t j = 0; j < tag.size(); ++j)
        {
            if (tag[j] == ';' || tag[j] == '\n' || tag[j] == '\r')
            {
                errorMsg = "Task tags cannot contain ';', newline, or carriage return characters";
                return false;
            }
        }
    }

    errorMsg.clear();
    return true;
}

bool TaskManager::addTask(const Task &task, std::string &errorMsg, int *assignedId)
{
    if (task.id < 0)
    {
        errorMsg = "Task ID cannot be negative";
        return false;
    }

    Task normalized = normalizeTask(task);
    if (normalized.id == 0)
    {
        normalized.id = nextId;
    }
    else if (hasTaskWithId(normalized.id))
    {
        errorMsg = "Task with ID " + std::to_string(normalized.id) + " already exists";
        return false;
    }

    if (!validateTask(normalized, errorMsg))
    {
        return false;
    }

    tasks.push_back(normalized);
    if (normalized.id >= nextId)
    {
        if (normalized.id >= std::numeric_limits<int>::max())
        {
            nextId = std::numeric_limits<int>::max();
        }
        else
        {
            nextId = normalized.id + 1;
        }
    }

    if (assignedId != nullptr)
    {
        *assignedId = normalized.id;
    }

    return true;
}

bool TaskManager::removeTaskById(int id)
{
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            tasks.erase(tasks.begin() + static_cast<std::ptrdiff_t>(i));
            return true;
        }
    }
    return false;
}

bool TaskManager::markAsCompleted(int id, bool completed)
{
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            tasks[i].status = completed;
            return true;
        }
    }
    return false;
}

bool TaskManager::updateTask(int id, const Task &updatedTask, std::string &errorMsg)
{
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            Task candidate = normalizeTask(updatedTask);
            candidate.id = id;

            if (!validateTask(candidate, errorMsg))
            {
                return false;
            }

            tasks[i] = candidate;
            return true;
        }
    }

    errorMsg = "Task with ID " + std::to_string(id) + " not found";
    return false;
}

bool TaskManager::loadFromCSVString(const std::string &content, std::string &errorMsg)
{
    std::string cleanedContent = stripUtf8Bom(content);
    std::istringstream stream(cleanedContent);

    std::vector<Task> parsedTasks;
    std::unordered_set<int> seenIds;

    std::string line;
    int lineNumber = 0;
    bool checkedHeader = false;

    while (std::getline(stream, line))
    {
        ++lineNumber;

        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        if (trim(line).empty())
        {
            continue;
        }

        std::vector<std::string> fields;
        std::string parseError;
        if (!parseCsvLine(line, fields, parseError))
        {
            errorMsg = "CSV line " + std::to_string(lineNumber) + ": " + parseError;
            return false;
        }

        if (!checkedHeader)
        {
            checkedHeader = true;
            if (isCsvHeaderRow(fields))
            {
                continue;
            }
        }

        if (fields.size() != 5 && fields.size() != 6)
        {
            errorMsg = "CSV line " + std::to_string(lineNumber) + ": expected 5 or 6 columns, got " +
                       std::to_string(fields.size());
            return false;
        }

        Task task;
        if (!parseStrictInt(fields[0], task.id))
        {
            errorMsg = "CSV line " + std::to_string(lineNumber) + ": invalid integer ID";
            return false;
        }

        task.name = fields[1];

        if (!parseStrictInt(fields[2], task.priority))
        {
            errorMsg = "CSV line " + std::to_string(lineNumber) + ": invalid integer priority";
            return false;
        }

        if (!parseBoolField(fields[3], task.status))
        {
            errorMsg = "CSV line " + std::to_string(lineNumber) + ": invalid status (expected true/false or 1/0)";
            return false;
        }

        task.deadline = fields[4];

        if (fields.size() == 6)
        {
            task.tags = splitTagsField(fields[5]);
        }

        task = normalizeTask(task);

        std::string validationError;
        if (!validateTask(task, validationError))
        {
            errorMsg = "CSV line " + std::to_string(lineNumber) + ": " + validationError;
            return false;
        }

        if (seenIds.find(task.id) != seenIds.end())
        {
            errorMsg = "CSV line " + std::to_string(lineNumber) + ": duplicate task ID " + std::to_string(task.id);
            return false;
        }

        seenIds.insert(task.id);
        parsedTasks.push_back(std::move(task));
    }

    tasks = std::move(parsedTasks);
    recalculateNextId();
    errorMsg.clear();
    return true;
}

bool TaskManager::loadFromCSV(const std::string &filepath, std::string &errorMsg)
{
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        errorMsg = "Cannot open CSV file for reading: " + filepath;
        return false;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return loadFromCSVString(buffer.str(), errorMsg);
}

std::string TaskManager::exportToCSVString() const
{
    std::ostringstream out;
    out << "id,name,priority,status,deadline,tags\n";

    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        const Task &t = tasks[i];
        out << t.id << ',' << escapeCsvField(t.name) << ',' << t.priority << ',' << (t.status ? "true" : "false") << ','
            << escapeCsvField(t.deadline) << ',' << escapeCsvField(joinTagsField(t.tags)) << '\n';
    }

    return out.str();
}

bool TaskManager::saveToCSV(const std::string &filepath, std::string &errorMsg) const
{
    std::ofstream file(filepath);
    if (!file.is_open())
    {
        errorMsg = "Cannot open CSV file for writing: " + filepath;
        return false;
    }

    file << exportToCSVString();
    if (!file.good())
    {
        errorMsg = "Failed while writing CSV file: " + filepath;
        return false;
    }

    errorMsg.clear();
    return true;
}

bool TaskManager::loadFromJSONString(const std::string &content, std::string &errorMsg)
{
    nlohmann::json parsed;
    try
    {
        parsed = nlohmann::json::parse(stripUtf8Bom(content));
    }
    catch (const nlohmann::json::exception &e)
    {
        errorMsg = std::string("Invalid JSON syntax: ") + e.what();
        return false;
    }

    if (!parsed.is_array())
    {
        errorMsg = "JSON root must be an array of task objects";
        return false;
    }

    std::vector<Task> parsedTasks;
    std::unordered_set<int> seenIds;

    for (std::size_t i = 0; i < parsed.size(); ++i)
    {
        const nlohmann::json &item = parsed[i];
        if (!item.is_object())
        {
            errorMsg = "JSON item #" + std::to_string(i) + " must be an object";
            return false;
        }

        if (!item.contains("id") || !item["id"].is_number_integer())
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": missing or non-integer 'id'";
            return false;
        }
        if (!item.contains("name") || !item["name"].is_string())
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": missing or non-string 'name'";
            return false;
        }
        if (!item.contains("priority") || !item["priority"].is_number_integer())
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": missing or non-integer 'priority'";
            return false;
        }
        if (!item.contains("status") || !item["status"].is_boolean())
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": missing or non-boolean 'status'";
            return false;
        }
        if (!item.contains("deadline") || !item["deadline"].is_string())
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": missing or non-string 'deadline'";
            return false;
        }

        Task task;
        if (!parseJsonInt(item["id"], task.id) || task.id <= 0)
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": 'id' must be an integer in range [1, INT_MAX]";
            return false;
        }
        task.name = item["name"].get<std::string>();
        if (!parseJsonInt(item["priority"], task.priority))
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": 'priority' is out of integer range";
            return false;
        }
        task.status = item["status"].get<bool>();
        task.deadline = item["deadline"].get<std::string>();

        if (item.contains("tags"))
        {
            if (!item["tags"].is_array())
            {
                errorMsg = "JSON item #" + std::to_string(i) + ": 'tags' must be an array of strings";
                return false;
            }
            for (std::size_t tIdx = 0; tIdx < item["tags"].size(); ++tIdx)
            {
                if (!item["tags"][tIdx].is_string())
                {
                    errorMsg = "JSON item #" + std::to_string(i) + ": every tag must be a string";
                    return false;
                }
                task.tags.push_back(item["tags"][tIdx].get<std::string>());
            }
        }

        task = normalizeTask(task);

        std::string validationError;
        if (!validateTask(task, validationError))
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": " + validationError;
            return false;
        }

        if (seenIds.find(task.id) != seenIds.end())
        {
            errorMsg = "JSON item #" + std::to_string(i) + ": duplicate task ID " + std::to_string(task.id);
            return false;
        }

        seenIds.insert(task.id);
        parsedTasks.push_back(std::move(task));
    }

    tasks = std::move(parsedTasks);
    recalculateNextId();
    errorMsg.clear();
    return true;
}

bool TaskManager::loadFromJSON(const std::string &filepath, std::string &errorMsg)
{
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        errorMsg = "Cannot open JSON file for reading: " + filepath;
        return false;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return loadFromJSONString(buffer.str(), errorMsg);
}

std::string TaskManager::exportToJSONString(int indent) const
{
    nlohmann::json j = tasks;
    return j.dump(indent);
}

bool TaskManager::saveToJSON(const std::string &filepath, std::string &errorMsg) const
{
    std::ofstream file(filepath);
    if (!file.is_open())
    {
        errorMsg = "Cannot open JSON file for writing: " + filepath;
        return false;
    }

    file << exportToJSONString(2) << '\n';
    if (!file.good())
    {
        errorMsg = "Failed while writing JSON file: " + filepath;
        return false;
    }

    errorMsg.clear();
    return true;
}

const Task *TaskManager::getTaskById(int id) const
{
    for (std::size_t i = 0; i < tasks.size(); ++i)
    {
        if (tasks[i].id == id)
        {
            return &tasks[i];
        }
    }
    return nullptr;
}

const std::vector<Task> &TaskManager::getAllTasks() const
{
    return tasks;
}

void TaskManager::setTasks(const std::vector<Task> &newTasks)
{
    tasks = newTasks;
    recalculateNextId();
}

void TaskManager::clear()
{
    tasks.clear();
    nextId = 1;
}

int TaskManager::getNextId() const
{
    return nextId;
}