# Backend (C++17)

## Быстрый старт (полный стек)

```bash
# 1. Бэкенд
cmake -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
./build/Debug/task_server.exe

# 2. Фронтенд (в другом терминале)
cd ../frontend
npm install
npm run dev
# Открыть http://localhost:5173
```

## Сборка бэкенда

```bash
cmake -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j
./build/Debug/task_tests.exe   # тесты
```

## Запуск сервера

```bash
# Порт 8080
./build/Debug/task_server.exe
```

Сервер поднимется на `http://localhost:8080`

## Эндпоинты

| Метод | Путь | Описание |
|-------|------|----------|
| GET | `/api/health` | Проверка работоспособности |
| GET | `/api/tasks` | Список всех задач |
| POST | `/api/tasks` | Создать задачу |
| PUT | `/api/tasks/{id}` | Обновить задачу |
| DELETE | `/api/tasks/{id}` | Удалить задачу |
| POST | `/api/tasks/import` | Импорт JSON/CSV |
| GET | `/api/stats` | Статистика |
| GET | `/api/tasks/recommended` | Рекомендованный порядок |
| GET | `/api/benchmarks` | Бенчмарки алгоритмов |

## Импорт задач

```bash
# JSON
curl -X POST http://localhost:8080/api/tasks/import \
  -H "Content-Type: application/json" \
  -d @import_test.json

# CSV
curl -X POST http://localhost:8080/api/tasks/import \
  -H "Content-Type: application/json" \
  -d '{"format":"csv","content":"id,name,priority,status,deadline,tags\n1,Task,5,false,2026-12-10,tag1"}'
```

## Структура

```
backend/
├── include/          # Заголовочные файлы
├── src/              # Реализация
│   ├── TaskManager.cpp
│   ├── Algorithms.cpp
│   ├── DependencyGraph.cpp
│   ├── Benchmark.cpp
│   ├── Statistics.cpp
│   ├── Server.cpp
│   └── main.cpp
```

## Зависимости (скачиваются автоматически)

- **nlohmann/json** — JSON
- **cpp-httplib** — HTTP сервер
- **doctest** — тесты

## Полезные команды

```bash
# Пересборка после изменений
cmake --build build -j

# Очистка сборки
rm -rf build

# Форматирование (clang-format)
clang-format -i backend/include/*.h backend/src/*.cpp
```