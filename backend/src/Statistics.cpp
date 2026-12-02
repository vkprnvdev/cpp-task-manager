#include "Statistics.h"

nlohmann::json Statistics::calculateStats(const std::vector<Task> & /*tasks*/)
{
    // TODO (Роль 4): Подсчёт completed, pending и распределения по приоритетам 1..10
    return {{"total", 0}, {"completed", 0}, {"pending", 0}, {"byPriority", nlohmann::json::object()}};
}