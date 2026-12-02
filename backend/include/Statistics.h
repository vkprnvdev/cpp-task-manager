#pragma once

#include "Task.h"
#include <nlohmann/json.hpp>
#include <vector>

class Statistics
{
  public:
    static nlohmann::json calculateStats(const std::vector<Task> &tasks);
};