#pragma once

#include <nlohmann/json.hpp>

class Benchmark
{
  public:
    // Замеры на размерах: 100, 500, 1000, 5000, 10000, 50000
    static nlohmann::json runAllBenchmarks();
};