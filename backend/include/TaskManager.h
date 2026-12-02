#pragma once

#include "Task.h"
#include <string>
#include <vector>

class TaskManager
{
  private:
    std::vector<Task> tasks;
    int nextId = 1;

    bool hasTaskWithId(int id) const;
    void recalculateNextId();

  public:
    bool validateTask(const Task &task, std::string &errorMsg) const;

    bool addTask(const Task &task, std::string &errorMsg, int *assignedId = nullptr);
    bool removeTaskById(int id);
    bool markAsCompleted(int id, bool completed = true);
    bool updateTask(int id, const Task &updatedTask, std::string &errorMsg);

    bool loadFromCSVString(const std::string &content, std::string &errorMsg);
    bool loadFromCSV(const std::string &filepath, std::string &errorMsg);
    std::string exportToCSVString() const;
    bool saveToCSV(const std::string &filepath, std::string &errorMsg) const;

    bool loadFromJSONString(const std::string &content, std::string &errorMsg);
    bool loadFromJSON(const std::string &filepath, std::string &errorMsg);
    std::string exportToJSONString(int indent = 2) const;
    bool saveToJSON(const std::string &filepath, std::string &errorMsg) const;

    const Task *getTaskById(int id) const;
    const std::vector<Task> &getAllTasks() const;
    void setTasks(const std::vector<Task> &newTasks);
    void clear();
    int getNextId() const;
};