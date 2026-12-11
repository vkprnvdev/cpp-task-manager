# Backend (C++17) & Full-Stack Run Guide

## Требования

- **C++17 компилятор** (`g++` / `clang++` / MSVC) + **CMake 3.16+**
- **Node.js 20+ и npm** (для веб-интерфейса в `frontend/`)
- Внешние C++ зависимости (`nlohmann/json`, `cpp-httplib`, `doctest`) скачиваются автоматически через `CMake FetchContent`.

---

## Быстрый старт (Linux / macOS / Windows)

### 1. Сборка C++ бэкенда и юнит-тестов

**Linux (Arch / Ubuntu) и macOS:**
```bash
cmake -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --parallel
./build/task_tests

**Windows (PowerShell + Visual Studio / MSVC):**
cmake -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --parallel
.\build\Release\task_tests.exe

**Windows (MinGW / MSYS2):**
cmake -B build -G "MinGW Makefiles" -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --parallel
./build/task_tests.exe