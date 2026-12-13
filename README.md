# tazik — менеджер задач (C++17 + React)

Клиент-серверная система управления задачами с приоритетами, дедлайнами, тегами, графом зависимостей и модулем бенчмарков.

Ключевое требование проекта — **все алгоритмы сортировки, поиска, структуры данных (BST, граф зависимостей, двоичная куча) и обходы написаны на C++17 вручную** без подключения `<algorithm>` и без использования `std::sort`, `std::find`, `std::binary_search`.

---

## Возможности системы

- **Управление задачами (CRUD):** создание, редактирование, удаление, переключение статуса, строгая валидация полей (`priority` 1–10, дедлайн `YYYY-MM-DD`, непустое название).
- **Импорт и экспорт:** атомарная загрузка и выгрузка списков задач в форматах **JSON** и **CSV**.
- **Сортировки (ручная реализация):** QuickSort, MergeSort и InsertionSort по приоритету, дедлайну или названию (по возрастанию и убыванию).
- **Поиск и фильтрация:** линейный поиск по подстроке в названии (регистронезависимый, включая кириллицу), бинарный поиск по ID и комбинационный фильтр (статус, диапазон приоритетов, диапазон дедлайнов, тег).
- **Выборка Top-N:** получение `N` наиболее приоритетных задач двумя способами — через полную сортировку и через итеративное двоичное дерево поиска (`BST`).
- **Граф зависимостей и рекомендации:** хранение зависимостей в виде списка смежности (если `A` зависит от `B`, сначала выполняется `B`), проверка на циклы через 3-цветный итеративный DFS с откатом циклического ребра на сервере, построение рекомендованного порядка выполнения (топологическая сортировка с учётом приоритетов) и SVG-визуализация графа.
- **Статистика и бенчмарки:** подсчёт выполненных/активных задач, распределение по приоритетам `1..10`, а также замеры производительности на `100`, `500`, `1 000`, `5 000`, `10 000` и `50 000` задачах с оценкой асимптотической сложности (доступны через REST API `GET /api/benchmarks` и используются для отчёта и тестирования).

---

## Архитектура и распределение ролей

Проект организован как монорепозиторий с разделением на C++17 REST-бэкенд и React SPA-фронтенд:

```text
cpp-task-manager/
├── .github/workflows/ci.yml   # Автосборка CMake и прогон юнит-тестов (GitHub Actions)
├── CMakeLists.txt             # Сборка task_core, task_server и task_tests + FetchContent
├── CONTRIBUTING.md            # Единый стандарт кода и контракты модулей
├── examples/                  # Готовые демо-наборы задач (JSON)
├── backend/
│   ├── include/               # Контракты (.h): Task, TaskManager, Algorithms, DependencyGraph, Benchmark, Statistics, Server
│   └── src/                   # Реализация модулей (.cpp) и main.cpp
├── tests/                     # 6 наборов юнит- и интеграционных тестов (doctest)
└── frontend/                  # Веб-интерфейс (React + Vite + Tailwind CSS v4)
```

| Роль | Зона ответственности | Основные файлы |
|---|---|---|
| **Роль 1** | Модель данных, CRUD, валидация, CSV/JSON парсер и экспорт | `Task.h`, `TaskManager.h/.cpp`, `test_task_manager.cpp` |
| **Роль 2** | Сортировки, линейный/бинарный поиск, фильтры, Top-N (Sort и BST) | `Algorithms.h/.cpp`, `test_algorithms.cpp` |
| **Роль 3** | Граф зависимостей (DFS, топологическая сортировка) и бенчмарки | `DependencyGraph.h/.cpp`, `Benchmark.h/.cpp`, `test_dependency_graph.cpp`, `test_benchmark.cpp` |
| **Роль 4** | Статистика, многопоточный HTTP-сервер (REST API + CORS) и React UI | `Statistics.h/.cpp`, `Server.h/.cpp`, `main.cpp`, `frontend/`, `test_statistics.cpp`, `test_server.cpp` |

---

## Стек технологий

- **Backend:** C++17, CMake 3.16+, `cpp-httplib` (REST API + CORS), `nlohmann/json` (сериализация), `doctest` (тестирование), `<chrono>` и `<random>` (бенчмарки). Все внешние C++ библиотеки загружаются автоматически через `CMake FetchContent`.
- **Frontend:** React 19, Vite 8, Tailwind CSS v4, Fetch API, Oxlint.
- **Инфраструктура:** Git/GitHub (отдельные ветки участников + Pull Requests), GitHub Actions CI, `clang-format`.

---

## Быстрый старт (Linux / macOS / Windows)

### Требования
- C++17 компилятор (`g++` / `clang++` / MSVC) и **CMake 3.16+**
- **Node.js 20+** и `npm`

### 1. Клонирование и сборка C++ бэкенда

> Рекомендуется собирать в режиме `Release` — тогда замеры через эндпоинт `GET /api/benchmarks` отражают реальную производительность алгоритмов.

**Linux (Arch / Ubuntu) и macOS:**
```bash
git clone https://github.com/vkprnvdev/cpp-task-manager.git
cd cpp-task-manager

cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --parallel
./build/task_tests
```

**Windows (PowerShell + Visual Studio / MSVC):**
```powershell
git clone https://github.com/vkprnvdev/cpp-task-manager.git
cd cpp-task-manager

cmake -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --parallel
.\build\Release\task_tests.exe
```

**Windows (MinGW / MSYS2):**
```bash
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --parallel
./build/task_tests.exe
```

### 2. Запуск полного стека (в двух терминалах)

**Терминал 1 — C++ сервер (`[http://127.0.0.1:8080](http://127.0.0.1:8080)`):**
- Linux / macOS: `./build/task_server`
- Windows (MSVC): `.\build\Release\task_server.exe`
- Windows (MinGW): `./build/task_server.exe`

Задачи и зависимости сохраняются в папку `data/` (`tasks.json`, `dependencies.json`) в каталоге, из которого запущен сервер, и загружаются при следующем запуске. Папка не попадает в git.

**Терминал 2 — React фронтенд (`http://localhost:5173`, одинаково на всех ОС):**
```bash
cd frontend
npm ci
npm run dev
```

Откройте **`http://localhost:5173`** в браузере (запросы `/api/*` автоматически проксируются Vite на `[http://127.0.0.1:8080](http://127.0.0.1:8080)`).

### Демо-данные
- **Задачи вместе со связями.** Перед первым запуском сервера скопируйте готовый набор в папку данных (из корня репозитория, откуда запускается сервер): `cp -r examples/demo data` (Windows: `xcopy examples\demo data\ /E /I`). Сервер загрузит 22 задачи и 25 связей между ними: сразу видны граф зависимостей, план выполнения и заблокированные задачи.
- **Только задачи.** Кнопка **«Импорт»** в веб-интерфейсе и файл **`examples/sample_tasks.json`** (те же 22 задачи). Импорт заменяет список и очищает связи, их можно добавить на странице «Зависимости».
- Для импорта через `curl` используется **`examples/import_test.json`**:
  ```bash
  curl -X POST http://127.0.0.1:8080/api/tasks/import \
    -H "Content-Type: application/json" \
    -d @examples/import_test.json
  ```

---

## REST API эндпоинты

| Метод | Путь | Назначение |
|---|---|---|
| `GET` | `/api/health` | Проверка доступности сервера |
| `GET` / `POST` | `/api/tasks` | Получение списка задач / создание новой задачи |
| `PUT` / `DELETE` | `/api/tasks/{id}` | Обновление задачи / удаление задачи и её рёбер в графе |
| `POST` | `/api/tasks/import` | Импорт задач из JSON или CSV (с очисткой графа зависимостей) |
| `GET` | `/api/tasks/export?format=csv\|json` | Экспорт задач в CSV или JSON |
| `GET` | `/api/tasks/sorted` | Сортировка (`method=quick\|merge\|insertion`, `field=priority\|deadline\|name`, `direction=asc\|desc`) |
| `GET` | `/api/tasks/search?q=...` | Линейный поиск по подстроке названия |
| `GET` | `/api/tasks/by-id?id=...` | Бинарный поиск задачи по ID |
| `GET` | `/api/tasks/filter` | Комбинационный фильтр (`status`, `minPriority`, `maxPriority`, `deadlineFrom`, `deadlineTo`, `tag`) |
| `GET` | `/api/tasks/top-n?n=...&method=sort\|bst` | Топ-N приоритетных задач через сортировку или BST |
| `GET` / `POST` / `DELETE` | `/api/dependencies` | Просмотр, добавление (с проверкой циклов DFS и откатом) и удаление зависимостей |
| `GET` | `/api/recommendations` | Рекомендованный порядок выполнения задач |
| `GET` | `/api/stats` | Статистика по статусам и распределению приоритетов `1..10` |
| `GET` | `/api/benchmarks` | Прогон бенчмарков (`100` – `50 000` задач) и оценка сложности (REST API для отчёта/тестирования) |

---

## Тестирование и контроль качества

- **Юнит- и интеграционные тесты (`doctest`):** 53 тест-кейса (624 проверки) покрывают `TaskManager`, все алгоритмы, `DependencyGraph`, `Benchmark`, `Statistics` и все HTTP-эндпоинты `Server`.
- **CI:** каждый Pull Request и пуш в `main` проверяется автоматически через GitHub Actions (`.github/workflows/ci.yml`).
- **Проверка фронтенда:**
  ```bash
  cd frontend && npm run lint && npm run build
  ```
- Подробная документация по бэкенду и правилам разработки: [`backend/README.md`](backend/README.md) и [`CONTRIBUTING.md`](CONTRIBUTING.md).