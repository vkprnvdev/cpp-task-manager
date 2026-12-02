#include "Benchmark.h"

nlohmann::json Benchmark::runAllBenchmarks()
{
    // TODO (Роль 3): Замеры std::chrono для сортировок, поисков и Top-N (Sort vs BST)
    return {{"status", "todo"}, {"sizes", {100, 500, 1000, 5000, 10000, 50000}}};
}