#include "TaskManager.h"

bool TaskManager::hasTaskWithId(int /*id*/) const
{
    return false;
}

void TaskManager::recalculateNextId()
{
    nextId = 1;
}

bool TaskManager::validateTask(const Task & /*task*/, std::string & /*errorMsg*/) const
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::addTask(const Task & /*task*/, std::string & /*errorMsg*/, int * /*assignedId*/)
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::removeTaskById(int /*id*/)
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::markAsCompleted(int /*id*/, bool /*completed*/)
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::updateTask(int /*id*/, const Task & /*updatedTask*/, std::string & /*errorMsg*/)
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::loadFromCSVString(const std::string & /*content*/, std::string & /*errorMsg*/)
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::loadFromCSV(const std::string & /*filepath*/, std::string & /*errorMsg*/)
{
    // TODO (Роль 1)
    return false;
}

std::string TaskManager::exportToCSVString() const
{
    // TODO (Роль 1)
    return "";
}

bool TaskManager::saveToCSV(const std::string & /*filepath*/, std::string & /*errorMsg*/) const
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::loadFromJSONString(const std::string & /*content*/, std::string & /*errorMsg*/)
{
    // TODO (Роль 1)
    return false;
}

bool TaskManager::loadFromJSON(const std::string & /*filepath*/, std::string & /*errorMsg*/)
{
    // TODO (Роль 1)
    return false;
}

std::string TaskManager::exportToJSONString(int /*indent*/) const
{
    // TODO (Роль 1)
    return "[]";
}

bool TaskManager::saveToJSON(const std::string & /*filepath*/, std::string & /*errorMsg*/) const
{
    // TODO (Роль 1)
    return false;
}

const Task *TaskManager::getTaskById(int /*id*/) const
{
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