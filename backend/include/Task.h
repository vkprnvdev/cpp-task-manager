#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

struct Task
{
    int id = 0;
    std::string name;
    int priority = 1;
    bool status = false;
    std::string deadline;
    std::vector<std::string> tags;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Task, id, name, priority, status, deadline, tags)
};