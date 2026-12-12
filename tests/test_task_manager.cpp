#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "TaskManager.h"
#include <cstdio>

TEST_CASE("CRUD operations and auto-increment ID")
{
    TaskManager tm;
    std::string err;

    int id1 = 0;
    Task t1{0, "  Write TaskManager  ", 9, false, "2026-12-10", {" backend ", "", "core"}};
    CHECK(tm.addTask(t1, err, &id1));
    CHECK(id1 == 1);

    const Task *saved = tm.getTaskById(1);
    REQUIRE(saved != nullptr);
    CHECK(saved->name == "Write TaskManager");
    CHECK(saved->tags.size() == 2);
    CHECK(saved->tags[0] == "backend");
    CHECK(saved->tags[1] == "core");

    // Явный ID обновляет nextId
    Task t5{5, "Explicit ID task", 5, false, "2026-12-15", {}};
    CHECK(tm.addTask(t5, err));
    CHECK(tm.getNextId() == 6);

    // Дубликат ID отклоняется
    Task dup{5, "Duplicate", 5, false, "2026-12-15", {}};
    CHECK_FALSE(tm.addTask(dup, err));

    // Отметка выполнения
    CHECK(tm.markAsCompleted(1));
    CHECK(tm.getTaskById(1)->status == true);
    CHECK_FALSE(tm.markAsCompleted(999));

    // Редактирование
    Task upd{999, "Updated name", 10, false, "2026-12-20", {"urgent"}};
    CHECK(tm.updateTask(1, upd, err));
    CHECK(tm.getTaskById(1)->id == 1);
    CHECK(tm.getTaskById(1)->name == "Updated name");
    CHECK(tm.getTaskById(1)->priority == 10);

    // Удаление
    CHECK(tm.removeTaskById(1));
    CHECK(tm.getTaskById(1) == nullptr);
    CHECK_FALSE(tm.removeTaskById(1));
}

TEST_CASE("Validation rules and calendar dates")
{
    TaskManager tm;
    std::string err;

    CHECK_FALSE(tm.addTask(Task{-1, "Neg ID", 5, false, "2026-12-01", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "   ", 5, false, "2026-12-01", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "Low prio", 0, false, "2026-12-01", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "High prio", 11, false, "2026-12-01", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "Bad date format", 5, false, "15.11.2026", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "Non-leap Feb 29", 5, false, "2026-02-29", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "April 31", 5, false, "2026-04-31", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "Bad tag", 5, false, "2026-12-01", {"a;b"}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "Line1\nLine2", 5, false, "2026-12-01", {}}, err));
    CHECK_FALSE(tm.addTask(Task{0, "Line1\rLine2", 5, false, "2026-12-01", {}}, err));

    // Високосный год и прошлая дата допустимы
    CHECK(tm.addTask(Task{0, "Leap day", 7, false, "2024-02-29", {}}, err));
}

TEST_CASE("Audit edge cases: CSV header check, JSON int overflow, INT_MAX nextId")
{
    TaskManager tm;
    std::string err;

    REQUIRE(tm.addTask(Task{0, "Existing task", 5, false, "2026-12-01", {}}, err));
    REQUIRE(tm.getAllTasks().size() == 1);

    // Одиночная строка "id" не является корректным CSV-заголовком и не должна стирать задачи
    CHECK_FALSE(tm.loadFromCSVString("id\n", err));
    CHECK(tm.getAllTasks().size() == 1);
    CHECK(tm.getTaskById(1) != nullptr);

    // Переполнение int в JSON не должно молча усекаться
    const std::string overflowIdJson =
        R"([{"id": 4294967297, "name": "Overflow", "priority": 5, "status": false, "deadline": "2026-12-01"}])";
    CHECK_FALSE(tm.loadFromJSONString(overflowIdJson, err));
    CHECK(tm.getAllTasks().size() == 1);

    const std::string overflowPrioJson =
        R"([{"id": 2, "name": "Overflow prio", "priority": 4294967297, "status": false, "deadline": "2026-12-01"}])";
    CHECK_FALSE(tm.loadFromJSONString(overflowPrioJson, err));
    CHECK(tm.getAllTasks().size() == 1);

    // Граничный INT_MAX не вызывает переполнения при пересчёте nextId
    const std::string maxIntJson =
        R"([{"id": 2147483647, "name": "Max ID", "priority": 5, "status": false, "deadline": "2026-12-01"}])";
    REQUIRE(tm.loadFromJSONString(maxIntJson, err));
    CHECK(tm.getNextId() == 2147483647);
}

TEST_CASE("CSV import, atomic rollback, and roundtrip")
{
    TaskManager tm;
    std::string err;

    // 5-колоночный CSV строго по методичке + 6-колоночный с кавычками и CRLF
    const std::string csv = "id,name,priority,status,deadline,tags\r\n"
                            "1,\"Fix bug, \"\"critical\"\"\",10,false,2026-12-05,backend;urgent\r\n"
                            "2,Simple 5-column task,4,1,2026-12-09\r\n";

    REQUIRE(tm.loadFromCSVString(csv, err));
    REQUIRE(tm.getAllTasks().size() == 2);
    CHECK(tm.getTaskById(1)->name == "Fix bug, \"critical\"");
    CHECK(tm.getTaskById(1)->tags.size() == 2);
    CHECK(tm.getTaskById(2)->status == true);
    CHECK(tm.getTaskById(2)->tags.empty());
    CHECK(tm.getNextId() == 3);

    // Атомарность: битая строка не должна сломать уже загруженные задачи
    const std::string brokenCsv = "id,name,priority,status,deadline\n"
                                  "10,Good task,5,false,2026-12-01\n"
                                  "11,Bad date task,5,false,2026-02-30\n";
    CHECK_FALSE(tm.loadFromCSVString(brokenCsv, err));
    CHECK(tm.getAllTasks().size() == 2);
    CHECK(tm.getTaskById(1) != nullptr);

    // Roundtrip: экспорт -> импорт
    std::string exported = tm.exportToCSVString();
    TaskManager tm2;
    REQUIRE(tm2.loadFromCSVString(exported, err));
    REQUIRE(tm2.getAllTasks().size() == 2);
    CHECK(tm2.getTaskById(1)->name == "Fix bug, \"critical\"");
    CHECK(tm2.getTaskById(1)->tags[1] == "urgent");
}

TEST_CASE("JSON import (with and without tags), rollback, and file I/O")
{
    TaskManager tm;
    std::string err;

    const std::string jsonInput = R"([
        {"id": 10, "name": "No tags task", "priority": 8, "status": false, "deadline": "2026-12-01"},
        {"id": 20, "name": "With tags", "priority": 3, "status": true, "deadline": "2026-12-12", "tags": ["ui", "react"]}
    ])";

    REQUIRE(tm.loadFromJSONString(jsonInput, err));
    REQUIRE(tm.getAllTasks().size() == 2);
    CHECK(tm.getTaskById(10)->tags.empty());
    CHECK(tm.getTaskById(20)->tags.size() == 2);
    CHECK(tm.getNextId() == 21);

    // Откат при невалидном приоритете
    const std::string badJson = R"([
        {"id": 1, "name": "Broken", "priority": 99, "status": false, "deadline": "2026-12-01"}
    ])";
    CHECK_FALSE(tm.loadFromJSONString(badJson, err));
    CHECK(tm.getAllTasks().size() == 2);

    // Проверка записи и чтения файлов на диске
    const std::string jsonPath = "test_tasks_tmp.json";
    const std::string csvPath = "test_tasks_tmp.csv";

    REQUIRE(tm.saveToJSON(jsonPath, err));
    REQUIRE(tm.saveToCSV(csvPath, err));

    TaskManager fromJson;
    TaskManager fromCsv;
    REQUIRE(fromJson.loadFromJSON(jsonPath, err));
    REQUIRE(fromCsv.loadFromCSV(csvPath, err));

    CHECK(fromJson.getAllTasks().size() == 2);
    CHECK(fromCsv.getAllTasks().size() == 2);
    CHECK(fromCsv.getTaskById(20)->name == "With tags");

    std::remove(jsonPath.c_str());
    std::remove(csvPath.c_str());
}