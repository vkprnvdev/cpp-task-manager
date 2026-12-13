# Команды запуска, сборки и тестирования `cpp-task-manager`

Шпаргалка для работы с проектом на **Linux (Arch / Ubuntu)**, **macOS** и **Windows 11 (MinGW / MSVC)**.

---

## 1. Требования

- **C++17 компилятор** (`g++`, `clang++` или MSVC) + **CMake 3.16+**
- **Git** (нужен также для загрузки `cpp-httplib` через `FetchContent`)
- **Node.js 22+ и npm** (для фронтенда на React + Vite)

### Быстрая установка на Windows 11 (PowerShell, через `winget`)

```powershell
winget install -e --id Git.Git
winget install -e --id Kitware.CMake
winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT
winget install -e --id OpenJS.NodeJS.22
```

> После установки **перезапусти терминал**, чтобы обновился `PATH`. Проверка: `git --version`, `cmake --version`, `g++ --version`, `node -v`.

---

## 2. Сборка C++ бэкенда и тестов

> **Рекомендуется собирать в `Release`:** тогда замеры `GET /api/benchmarks` показывают реальную производительность, а тесты проходят быстрее.

### Linux (Arch / Ubuntu) и macOS

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --parallel
```

### Windows 11 — PowerShell + MinGW (WinLibs)

> В PowerShell флаг с точкой обязательно брать в кавычки `"-DCMAKE_POLICY_VERSION_MINIMUM=3.5"`, иначе PowerShell разобьёт `3.5` на два аргумента.

```powershell
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
cmake --build build --parallel
```

### Windows 11 — PowerShell + Visual Studio (MSVC)

```powershell
cmake -B build "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
cmake --build build --config Release --parallel
```

### Чистая пересборка с нуля (если сломался кэш CMake)

- **Linux / macOS:**
  ```bash
  rm -rf build
  ```
- **Windows (PowerShell):**
  ```powershell
  Remove-Item -Recurse -Force build
  ```

---

## 3. Запуск C++ юнит-тестов (`doctest`)

### Полный прогон (55 тест-кейсов, включая серверные)

- **Linux / macOS:**
  ```bash
  ./build/task_tests
  ```
- **Windows (MinGW):**
  ```powershell
  .\build\task_tests.exe
  ```
- **Windows (MSVC):**
  ```powershell
  .\build\Release\task_tests.exe
  ```

### Выборочный запуск тестов

```bash
# Только не-серверные тесты (быстрый прогон ядра и алгоритмов)
./build/task_tests --test-case-exclude="*Server*"

# Только серверные тесты
./build/task_tests --test-case="*Server*"
```
*(На Windows замени `./build/task_tests` на `.\build\task_tests.exe`.)*

---

## 4. Запуск полного стека (Backend + Frontend)

Проект запускается **в двух отдельных терминалах**.

### Терминал 1 — C++ REST API сервер (`http://localhost:8080`)

- **Linux / macOS:**
  ```bash
  ./build/task_server
  ```
- **Windows (MinGW):**
  ```powershell
  .\build\task_server.exe
  ```
- **Windows (MSVC):**
  ```powershell
  .\build\Release\task_server.exe
  ```

### Терминал 2 — React фронтенд (`http://localhost:5173`)

Одинаково на всех ОС:

```bash
cd frontend
npm ci        # один раз после клонирования или обновления package-lock.json
npm run dev
```

После запуска открой **`http://localhost:5173`**. Все запросы `/api/*` автоматически проксируются Vite на `http://127.0.0.1:8080`.

> **Для демо-данных в браузере:** нажми **«Импорт»** и выбери `examples/sample_tasks.json` (а не `examples/import_test.json` — второй файл предназначен для `curl`).

---

## 5. Проверка фронтенда (линтер и production-сборка)

Одинаково на всех ОС (выполнять из `frontend/`):

```bash
cd frontend
npm run lint    # проверка oxlint (должно быть 0 warnings и 0 errors)
npm run build   # production-сборка Vite в frontend/dist
```

---

## 6. Проверки качества C++ кода

### Проверка запрета на `#include <algorithm>`

- **Linux / macOS:**
  ```bash
  grep -rn "<algorithm>" backend/ tests/ || echo "OK: no <algorithm>"
  ```
- **Windows (PowerShell):**
  ```powershell
  Select-String -Path backend\src\*.cpp, backend\include\*.h, tests\*.cpp -Pattern "<algorithm>"
  ```
  *(Пустой вывод означает, что всё чисто.)*

### Проверка предупреждений компилятора (`-Wall -Wextra -Wpedantic`)

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Ibackend/include -Ibuild/_deps/json-src/include -Ibuild/_deps/httplib-src -fsyntax-only backend/src/*.cpp
```

### Форматирование кода по `.clang-format`

```bash
clang-format -i backend/include/*.h backend/src/*.cpp tests/*.cpp
```

---

## 7. Полезные `curl`-команды для проверки API

Выполняются при запущенном `task_server` на порту `8080`:

```bash
# Проверка работоспособности сервера
curl http://127.0.0.1:8080/api/health

# Импорт готового тестового набора JSON
curl -X POST http://127.0.0.1:8080/api/tasks/import \
  -H "Content-Type: application/json" \
  -d @examples/import_test.json

# Экспорт текущих задач в CSV / JSON
curl "http://127.0.0.1:8080/api/tasks/export?format=csv"
curl "http://127.0.0.1:8080/api/tasks/export?format=json"

# Запуск бенчмарков (100 – 50 000 задач)
curl http://127.0.0.1:8080/api/benchmarks
```

---

## 8. Git-шпаргалка для этого репозитория

```bash
# Обновить локальный main
git checkout main
git pull --ff-only origin main

# Создать новую ветку от актуального main
git checkout -b feat/ui-ux

# Скачать чужой Pull Request #N во временную локальную ветку для проверки
git fetch origin pull/N/head:pr-N
git checkout pr-N

# Переключиться на реальную ветку из origin
git fetch origin
git checkout -t origin/ИМЯ_ВЕТКИ

# Выгрузить полный diff текущей ветки относительно main в файл
git diff --output=changes.diff main...HEAD

# Удалить сохранённый токен GitHub из Диспетчера учётных данных Windows (при уборке ПК)
cmdkey /delete:git:https://github.com
```
