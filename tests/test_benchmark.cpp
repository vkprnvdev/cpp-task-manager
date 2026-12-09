#include "Benchmark.h"
#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace
{
// Полный прогон бенчмарка делаем ОДИН раз на все тесты, чтобы не тормозить CI
const nlohmann::json &benchmarkReport()
{
    static const nlohmann::json report = Benchmark::runAllBenchmarks();
    return report;
}

bool isFiniteNonNegative(const nlohmann::json &value)
{
    if (!value.is_number())
    {
        return false;
    }
    const double number = value.get<double>();
    return std::isfinite(number) && number >= 0.0;
}
} // namespace

TEST_CASE("Benchmark: report содержит обязательные секции и meta")
{
    const nlohmann::json &report = benchmarkReport();

    CHECK(report.contains("meta"));
    CHECK(report.contains("sizes"));
    CHECK(report.contains("results"));
    CHECK(report.contains("complexity"));

    const char *const complexityKeys[] = {"quickSort",    "mergeSort",  "insertionSort", "linearSearch",
                                          "binarySearch", "topNBySort", "topNByBST"};
    for (const char *key : complexityKeys)
    {
        CHECK(report["complexity"].contains(key));
        CHECK(report["complexity"][key].is_string());
        CHECK(!report["complexity"][key].get<std::string>().empty());
    }

    CHECK(report["meta"]["unit"] == "us");
    CHECK(report["meta"]["topN"] == 10);
    CHECK(report["meta"]["seed"] == 42);
    CHECK(report["meta"]["sortField"] == "priority");
    CHECK(report["meta"]["insertionSortMaxSize"] == 5000);
    CHECK(report["meta"]["searchIterations"]["linear"] == 5);
    CHECK(report["meta"]["searchIterations"]["binary"] == 1000);
}

TEST_CASE("Benchmark: sizes и results согласованы")
{
    const nlohmann::json &report = benchmarkReport();
    const std::vector<int> expected = {100, 500, 1000, 5000, 10000, 50000};

    REQUIRE(report["sizes"].size() == expected.size());
    REQUIRE(report["results"].size() == expected.size());

    for (std::size_t i = 0; i < expected.size(); ++i)
    {
        CHECK(report["sizes"][i].get<int>() == expected[i]);
        CHECK(report["results"][i]["size"].get<int>() == expected[i]);
    }
}

TEST_CASE("Benchmark: у каждого результата есть все метрики")
{
    const nlohmann::json &report = benchmarkReport();

    for (const auto &result : report["results"])
    {
        CHECK(result.contains("sorting"));
        CHECK(result.contains("searching"));
        CHECK(result.contains("topN"));

        CHECK(result["sorting"].contains("quickSort"));
        CHECK(result["sorting"].contains("mergeSort"));
        CHECK(result["sorting"].contains("insertionSort"));
        CHECK(result["searching"].contains("linearSearch"));
        CHECK(result["searching"].contains("binarySearch"));
        CHECK(result["topN"].contains("bySort"));
        CHECK(result["topN"].contains("byBST"));
    }
}

TEST_CASE("Benchmark: числовые метрики конечны и неотрицательны")
{
    const nlohmann::json &report = benchmarkReport();

    for (const auto &result : report["results"])
    {
        CHECK(isFiniteNonNegative(result["sorting"]["quickSort"]));
        CHECK(isFiniteNonNegative(result["sorting"]["mergeSort"]));
        CHECK(isFiniteNonNegative(result["searching"]["linearSearch"]));
        CHECK(isFiniteNonNegative(result["searching"]["binarySearch"]));
        CHECK(isFiniteNonNegative(result["topN"]["bySort"]));
        CHECK(isFiniteNonNegative(result["topN"]["byBST"]));

        if (!result["sorting"]["insertionSort"].is_null())
        {
            CHECK(isFiniteNonNegative(result["sorting"]["insertionSort"]));
        }
    }
}

TEST_CASE("Benchmark: на максимальном размере сортировки и Top-N ненулевые")
{
    const nlohmann::json &report = benchmarkReport();
    const auto &last = report["results"].back();

    REQUIRE(last["size"].get<int>() == 50000);
    CHECK(last["sorting"]["quickSort"].get<double>() > 0.0);
    CHECK(last["sorting"]["mergeSort"].get<double>() > 0.0);
    CHECK(last["topN"]["bySort"].get<double>() > 0.0);
    CHECK(last["topN"]["byBST"].get<double>() > 0.0);
}

TEST_CASE("Benchmark: insertionSort считается только до 5000 включительно")
{
    const nlohmann::json &report = benchmarkReport();

    for (const auto &result : report["results"])
    {
        const int size = result["size"].get<int>();
        if (size <= 5000)
        {
            CHECK(result["sorting"]["insertionSort"].is_number());
        }
        else
        {
            CHECK(result["sorting"]["insertionSort"].is_null());
        }
    }
}