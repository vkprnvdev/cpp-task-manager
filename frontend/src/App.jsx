import { useState, useEffect, useCallback, useRef } from "react";
import { AlgorithmsPage, DependenciesPage } from "./AdvancedPages.jsx";
import { formatDate } from "./formatDate.js";
import "./index.css";

const API_BASE = "/api";

async function getApiError(response, fallback = "Ошибка запроса") {
  const payload = await response.json().catch(() => null);
  return payload?.error || fallback + " (HTTP " + response.status + ")";
}

async function requestJson(path, options) {
  const response = await fetch(API_BASE + path, options);
  if (!response.ok) throw new Error(await getApiError(response));
  if (response.status === 204) return null;
  return response.json();
}

function App() {
  const [activePage, setActivePage] = useState("tasks");
  const [toasts, setToasts] = useState([]);
  const mainRef = useRef(null);
  const hasMountedPage = useRef(false);

  const showToast = useCallback((message, type = "info") => {
    const id = Date.now();
    setToasts((prev) => [...prev, { id, message, type }]);
    setTimeout(
      () => setToasts((prev) => prev.filter((t) => t.id !== id)),
      4000,
    );
  }, []);

  useEffect(() => {
    if (!hasMountedPage.current) {
      hasMountedPage.current = true;
      return;
    }
    mainRef.current?.focus();
  }, [activePage]);

  return (
    <div className="app-shell">
      <a className="skip-link" href="#main-content">
        Перейти к содержимому
      </a>
      <header className="app-header">
        <h1 className="text-xl font-semibold text-brand-fg tracking-tight">
          Task Manager
        </h1>
        <nav className="app-nav" aria-label="Основная навигация">
          <button
            className={`btn ${activePage === "tasks" ? "btn-primary" : "btn-secondary"}`}
            onClick={() => setActivePage("tasks")}
            aria-pressed={activePage === "tasks"}
          >
            Задачи
          </button>
          <button
            className={`btn ${activePage === "stats" ? "btn-primary" : "btn-secondary"}`}
            onClick={() => setActivePage("stats")}
            aria-pressed={activePage === "stats"}
          >
            Статистика
          </button>
          <button
            className={`btn ${activePage === "recommended" ? "btn-primary" : "btn-secondary"}`}
            onClick={() => setActivePage("recommended")}
            aria-pressed={activePage === "recommended"}
          >
            Рекомендации
          </button>
          <button
            className={`btn ${activePage === "algorithms" ? "btn-primary" : "btn-secondary"}`}
            onClick={() => setActivePage("algorithms")}
            aria-pressed={activePage === "algorithms"}
          >
            Алгоритмы
          </button>
          <button
            className={`btn ${activePage === "dependencies" ? "btn-primary" : "btn-secondary"}`}
            onClick={() => setActivePage("dependencies")}
            aria-pressed={activePage === "dependencies"}
          >
            Зависимости
          </button>
        </nav>
      </header>

      <main className="app-main" id="main-content" ref={mainRef} tabIndex={-1}>
        {activePage === "tasks" && <TasksPage showToast={showToast} />}
        {activePage === "algorithms" && <AlgorithmsPage />}
        {activePage === "dependencies" && <DependenciesPage />}
        {activePage === "stats" && <StatsPage />}
        {activePage === "recommended" && <RecommendedPage />}
      </main>

      <div
        className="toast-container"
        aria-live="polite"
        aria-relevant="additions"
      >
        {toasts.map((toast) => (
          <div key={toast.id} className={`toast ${toast.type}`}>
            <span>{toast.message}</span>
          </div>
        ))}
      </div>
    </div>
  );
}

// ==================== Tasks Page ====================
function TasksPage({ showToast }) {
  const importFileRef = useRef(null);
  const [tasks, setTasks] = useState([]);
  const [loading, setLoading] = useState(true);
  const [modalOpen, setModalOpen] = useState(false);
  const [editingTask, setEditingTask] = useState(null);
  const [formData, setFormData] = useState({
    name: "",
    priority: 5,
    deadline: "",
    status: false,
    tags: "",
  });
  const [submitting, setSubmitting] = useState(false);

  const fetchTasks = useCallback(async () => {
    try {
      const data = await requestJson("/tasks");
      setTasks(data);
    } catch (err) {
      showToast(err.message || "Ошибка загрузки задач", "error");
    } finally {
      setLoading(false);
    }
  }, [showToast]);

  useEffect(() => {
    let active = true;
    requestJson("/tasks")
      .then((data) => {
        if (active) setTasks(data);
      })
      .catch((error) => {
        if (active)
          showToast(error.message || "Ошибка загрузки задач", "error");
      })
      .finally(() => {
        if (active) setLoading(false);
      });
    return () => {
      active = false;
    };
  }, [showToast]);

  // Listen for Esc only while the form is open, and remove the listener when it closes
  useEffect(() => {
    if (!modalOpen) return;
    const closeOnEscape = (event) => {
      if (event.key === "Escape") setModalOpen(false);
    };
    window.addEventListener("keydown", closeOnEscape);
    return () => window.removeEventListener("keydown", closeOnEscape);
  }, [modalOpen]);

  const openCreateModal = () => {
    setEditingTask(null);
    setFormData({
      name: "",
      priority: 5,
      deadline: "",
      status: false,
      tags: "",
    });
    setModalOpen(true);
  };

  const openEditModal = (task) => {
    setEditingTask(task);
    setFormData({
      name: task.name,
      priority: task.priority,
      deadline: task.deadline,
      status: task.status,
      tags: task.tags.join(", "),
    });
    setModalOpen(true);
  };

  const handleSubmit = async (e) => {
    e.preventDefault();
    setSubmitting(true);
    try {
      const payload = {
        name: formData.name.trim(),
        priority: parseInt(formData.priority),
        deadline: formData.deadline,
        status: formData.status,
        tags: formData.tags
          .split(",")
          .map((t) => t.trim())
          .filter(Boolean),
      };
      const url = editingTask
        ? `${API_BASE}/tasks/${editingTask.id}`
        : `${API_BASE}/tasks`;
      const method = editingTask ? "PUT" : "POST";
      const res = await fetch(url, {
        method,
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(payload),
      });
      if (!res.ok) {
        const err = await res.json();
        throw new Error(err.error || "Ошибка сохранения");
      }
      showToast(editingTask ? "Задача обновлена" : "Задача создана", "success");
      setModalOpen(false);
      fetchTasks();
    } catch (err) {
      showToast(err.message, "error");
    } finally {
      setSubmitting(false);
    }
  };

  const handleDelete = async (id) => {
    if (!window.confirm("Удалить задачу?")) return;
    try {
      const res = await fetch(`${API_BASE}/tasks/${id}`, { method: "DELETE" });
      if (!res.ok) throw new Error("Ошибка удаления");
      showToast("Задача удалена", "success");
      fetchTasks();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  const handleToggleStatus = async (task) => {
    try {
      const res = await fetch(`${API_BASE}/tasks/${task.id}`, {
        method: "PUT",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ ...task, status: !task.status }),
      });
      if (!res.ok) throw new Error("Ошибка обновления");
      fetchTasks();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  const handleImport = async (e) => {
    const file = e.target.files[0];
    if (!file) return;
    try {
      const text = await file.text();
      const isJson = file.name.toLowerCase().endsWith(".json");
      const res = await fetch(API_BASE + "/tasks/import", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          format: isJson ? "json" : "csv",
          content: text,
        }),
      });
      if (!res.ok) throw new Error(await getApiError(res, "Ошибка импорта"));
      showToast(`${isJson ? "JSON" : "CSV"} импортирован`, "success");
      fetchTasks();
    } catch (err) {
      showToast(err.message || "Ошибка импорта", "error");
    } finally {
      e.target.value = "";
    }
  };

  if (loading)
    return (
      <div className="loading">
        <div className="spinner"></div>Загрузка...
      </div>
    );

  return (
    <div className="flex flex-col gap-6">
      <div className="page-header flex items-center justify-between flex-wrap gap-4">
        <div>
          <h2 className="text-2xl font-semibold text-brand-fg tracking-tight">
            Задачи
          </h2>
          <p className="text-brand-fg-muted">Управление списком задач</p>
        </div>
        <div className="flex gap-3 flex-wrap items-center">
          <input
            type="file"
            accept=".json,.csv"
            onChange={handleImport}
            className="hidden"
            id="import-file"
            ref={importFileRef}
          />
          <button
            type="button"
            className="btn btn-secondary"
            aria-label="Импортировать файл JSON или CSV"
            onClick={() => importFileRef.current?.click()}
          >
            Импорт
          </button>
          <button className="btn btn-primary" onClick={openCreateModal}>
            + Добавить задачу
          </button>
        </div>
      </div>

      {tasks.length === 0 ? (
        <div className="card">
          <div className="empty-state">
            <svg
              className="empty-state-icon"
              viewBox="0 0 24 24"
              fill="none"
              stroke="currentColor"
              strokeWidth="1.5"
            >
              <path d="M9 5H7a2 2 0 00-2 2v12a2 2 0 002 2h10a2 2 0 002-2V7a2 2 0 00-2-2h-2M9 5a2 2 0 002 2h2a2 2 0 002-2M9 5a2 2 0 012-2h2a2 2 0 012 2" />
            </svg>
            <p className="empty-state-title">Нет задач</p>
            <p className="empty-state-text">
              Создайте первую задачу или импортируйте из файла
            </p>
          </div>
        </div>
      ) : (
        <div className="card overflow-x-auto">
          <table>
            <thead>
              <tr>
                <th>ID</th>
                <th>Название</th>
                <th>Приоритет</th>
                <th>Дедлайн</th>
                <th>Статус</th>
                <th>Теги</th>
                <th className="w-[120px]">Действия</th>
              </tr>
            </thead>
            <tbody>
              {tasks.map((task) => (
                <tr key={task.id}>
                  <td className="tabular-nums text-brand-fg-muted">
                    {task.id}
                  </td>
                  <td className="font-medium">{task.name}</td>
                  <td>
                    <span className="badge badge-priority">
                      {task.priority}
                    </span>
                  </td>
                  <td className="text-brand-fg-muted">
                    {formatDate(task.deadline)}
                  </td>
                  <td>
                    <span
                      className={`badge ${task.status ? "badge-status-completed" : "badge-status-pending"}`}
                    >
                      {task.status ? "Выполнено" : "Активно"}
                    </span>
                  </td>
                  <td>
                    <div className="flex flex-wrap gap-1">
                      {task.tags.map((tag) => (
                        <span key={tag} className="badge badge-tag">
                          {tag}
                        </span>
                      ))}
                    </div>
                  </td>
                  <td>
                    <div className="flex gap-1">
                      <button
                        type="button"
                        className="btn btn-ghost"
                        onClick={() => handleToggleStatus(task)}
                        title={
                          task.status
                            ? "Отметить активной"
                            : "Отметить выполненной"
                        }
                        aria-label={
                          task.status
                            ? "Отметить активной"
                            : "Отметить выполненной"
                        }
                      >
                        <svg
                          aria-hidden="true"
                          viewBox="0 0 24 24"
                          fill="none"
                          stroke="currentColor"
                          strokeWidth="1.8"
                        >
                          {task.status ? (
                            <path d="M4 4v6h6M5.5 14a7 7 0 1 0 1.2-6.7L4 10" />
                          ) : (
                            <path d="m5 12 4.2 4.2L19 6.5" />
                          )}
                        </svg>
                      </button>
                      <button
                        type="button"
                        className="btn btn-ghost"
                        onClick={() => openEditModal(task)}
                        title="Редактировать"
                        aria-label="Редактировать задачу"
                      >
                        <svg
                          aria-hidden="true"
                          viewBox="0 0 24 24"
                          fill="none"
                          stroke="currentColor"
                          strokeWidth="1.8"
                        >
                          <path d="m14 5 5 5M4 20l4.3-1 10.9-10.9a2.1 2.1 0 0 0-3-3L5.3 16 4 20Z" />
                        </svg>
                      </button>
                      <button
                        type="button"
                        className="btn btn-ghost btn-danger"
                        onClick={() => handleDelete(task.id)}
                        title="Удалить"
                        aria-label="Удалить задачу"
                      >
                        <svg
                          aria-hidden="true"
                          viewBox="0 0 24 24"
                          fill="none"
                          stroke="currentColor"
                          strokeWidth="1.8"
                        >
                          <path d="M4 7h16M9 7V4h6v3m3 0-1 13H7L6 7m4 3v6m4-6v6" />
                        </svg>
                      </button>
                    </div>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}

      {modalOpen && (
        <div className="modal-overlay">
          <div className="modal">
            <div className="modal-header">
              <h3 className="modal-title">
                {editingTask ? "Редактировать задачу" : "Новая задача"}
              </h3>
              <button
                type="button"
                className="modal-close"
                onClick={() => setModalOpen(false)}
                aria-label="Закрыть окно"
              >
                ✕
              </button>
            </div>
            <form onSubmit={handleSubmit}>
              <div className="modal-body space-y-5">
                <div>
                  <label className="form-label" htmlFor="task-name">
                    Название *
                  </label>
                  <input
                    id="task-name"
                    type="text"
                    className="form-input mt-1.5 w-full"
                    value={formData.name}
                    onChange={(e) =>
                      setFormData((prev) => ({ ...prev, name: e.target.value }))
                    }
                    required
                    placeholder="Название задачи"
                    autoFocus
                  />
                </div>
                <div className="grid gap-4 sm:grid-cols-2">
                  <div>
                    <label className="form-label" htmlFor="task-priority">
                      Приоритет (1-10)
                    </label>
                    <select
                      id="task-priority"
                      className="form-select mt-1.5 w-full"
                      value={formData.priority}
                      onChange={(e) =>
                        setFormData((prev) => ({
                          ...prev,
                          priority: parseInt(e.target.value),
                        }))
                      }
                    >
                      {[10, 9, 8, 7, 6, 5, 4, 3, 2, 1].map((p) => (
                        <option key={p} value={p}>
                          {p}
                        </option>
                      ))}
                    </select>
                  </div>
                  <div>
                    <label className="form-label" htmlFor="task-deadline">
                      Дедлайн *
                    </label>
                    <input
                      id="task-deadline"
                      type="date"
                      className="form-input mt-1.5 w-full"
                      value={formData.deadline}
                      required
                      onChange={(e) =>
                        setFormData((prev) => ({
                          ...prev,
                          deadline: e.target.value,
                        }))
                      }
                    />
                  </div>
                </div>
                <div>
                  <label className="form-label" htmlFor="task-tags">
                    Теги (через запятую)
                  </label>
                  <input
                    id="task-tags"
                    type="text"
                    className="form-input mt-1.5 w-full"
                    value={formData.tags}
                    onChange={(e) =>
                      setFormData((prev) => ({ ...prev, tags: e.target.value }))
                    }
                    placeholder="backend, urgent, api"
                  />
                </div>
                <div>
                  <label className="flex items-center gap-2 cursor-pointer">
                    <input
                      type="checkbox"
                      checked={formData.status}
                      onChange={(e) =>
                        setFormData((prev) => ({
                          ...prev,
                          status: e.target.checked,
                        }))
                      }
                      className="w-4.5 h-4.5 accent-accent"
                    />
                    <span className="form-label mb-0">Выполнено</span>
                  </label>
                </div>
              </div>
              <div className="modal-footer">
                <button
                  type="button"
                  className="btn btn-secondary"
                  onClick={() => setModalOpen(false)}
                >
                  Отмена
                </button>
                <button
                  type="submit"
                  className="btn btn-primary"
                  disabled={submitting}
                >
                  {submitting
                    ? "Сохранение..."
                    : editingTask
                      ? "Сохранить"
                      : "Создать"}
                </button>
              </div>
            </form>
          </div>
        </div>
      )}
    </div>
  );
}

// ==================== Stats Page ====================
function StatsPage() {
  const [stats, setStats] = useState(null);
  const [loading, setLoading] = useState(true);

  useEffect(() => {
    fetch(`${API_BASE}/stats`)
      .then((res) => res.json())
      .then((data) => {
        setStats(data);
        setLoading(false);
      })
      .catch(() => setLoading(false));
  }, []);

  if (loading)
    return (
      <div className="loading">
        <div className="spinner"></div>Загрузка...
      </div>
    );
  if (!stats)
    return <div className="error-message">Не удалось загрузить статистику</div>;

  const maxCount = Math.max(...Object.values(stats.byPriority || {}), 1);

  return (
    <div className="flex flex-col gap-6">
      <div className="page-header flex items-center justify-between flex-wrap gap-4">
        <div>
          <h2 className="text-2xl font-semibold text-brand-fg tracking-tight">
            Статистика
          </h2>
          <p className="text-brand-fg-muted">
            Обзор задач и распределение приоритетов
          </p>
        </div>
      </div>

      <div className="stats-grid">
        <div className="stat-card total">
          <span className="stat-label">Всего задач</span>
          <span className="stat-value">{stats.total}</span>
        </div>
        <div className="stat-card completed">
          <span className="stat-label">Выполнено</span>
          <span className="stat-value">{stats.completed}</span>
        </div>
        <div className="stat-card pending">
          <span className="stat-label">В работе</span>
          <span className="stat-value">{stats.pending}</span>
        </div>
      </div>

      <div className="card">
        <div className="card-header">
          <h3 className="card-title">Распределение по приоритетам</h3>
        </div>
        <div className="card-body">
          <div className="priority-distribution">
            {[10, 9, 8, 7, 6, 5, 4, 3, 2, 1].map((p) => {
              const count = stats.byPriority?.[p] || 0;
              const width = (count / maxCount) * 100;
              return (
                <div key={p} className="priority-bar-row">
                  <span className="priority-label">{p}</span>
                  <div className="priority-bar-track">
                    <div
                      className="priority-bar-fill"
                      style={{ width: `${width}%` }}
                    ></div>
                  </div>
                  <span className="priority-count">{count}</span>
                </div>
              );
            })}
          </div>
        </div>
      </div>
    </div>
  );
}

// ==================== Recommended Page ====================
function RecommendedPage() {
  const [tasks, setTasks] = useState([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");

  useEffect(() => {
    requestJson("/recommendations")
      .then((data) => {
        setTasks(data);
        setLoading(false);
      })
      .catch((requestError) => {
        setError(requestError.message);
        setLoading(false);
      });
  }, []);

  if (loading)
    return (
      <div className="loading">
        <div className="spinner"></div>Загрузка...
      </div>
    );
  if (error)
    return (
      <div className="api-error" role="alert">
        <strong>Не удалось загрузить рекомендации</strong>
        <span>{error}</span>
      </div>
    );

  return (
    <div className="flex flex-col gap-6">
      <div className="page-header flex items-center justify-between flex-wrap gap-4">
        <div>
          <h2 className="text-2xl font-semibold text-brand-fg tracking-tight">
            Рекомендованный порядок
          </h2>
          <p className="text-brand-fg-muted">
            Топологическая сортировка с учётом приоритетов и зависимостей
          </p>
        </div>
      </div>

      {tasks.length === 0 ? (
        <div className="card">
          <div className="empty-state">
            <svg
              className="empty-state-icon"
              viewBox="0 0 24 24"
              fill="none"
              stroke="currentColor"
              strokeWidth="1.5"
            >
              <path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z" />
            </svg>
            <p className="empty-state-title">Нет задач</p>
            <p className="empty-state-text">
              Добавьте задачи, чтобы увидеть рекомендации
            </p>
          </div>
        </div>
      ) : (
        <div className="card overflow-x-auto">
          <table>
            <thead>
              <tr>
                <th>#</th>
                <th>Название</th>
                <th>Приоритет</th>
                <th>Дедлайн</th>
                <th>Статус</th>
                <th>Теги</th>
              </tr>
            </thead>
            <tbody>
              {tasks.map((task, idx) => (
                <tr key={task.id} style={{ opacity: task.status ? 0.6 : 1 }}>
                  <td className="font-bold text-accent">{idx + 1}</td>
                  <td className="font-medium">{task.name}</td>
                  <td>
                    <span className="badge badge-priority">
                      {task.priority}
                    </span>
                  </td>
                  <td className="text-brand-fg-muted">
                    {formatDate(task.deadline)}
                  </td>
                  <td>
                    <span
                      className={`badge ${task.status ? "badge-status-completed" : "badge-status-pending"}`}
                    >
                      {task.status ? "Выполнено" : "Активно"}
                    </span>
                  </td>
                  <td>
                    <div className="flex flex-wrap gap-1">
                      {task.tags.map((tag) => (
                        <span key={tag} className="badge badge-tag">
                          {tag}
                        </span>
                      ))}
                    </div>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </div>
  );
}

export default App;
