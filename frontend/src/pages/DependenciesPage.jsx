import { useCallback, useEffect, useMemo, useState } from "react";
import { GitFork, Trash2 } from "lucide-react";
import {
  addDependency,
  getDependencies,
  removeDependency,
} from "../api/planning.js";
import { getTasks } from "../api/tasks.js";
import EmptyState from "../components/EmptyState.jsx";
import PageHeader from "../components/PageHeader.jsx";
import DependencyGraph from "../components/dependencies/DependencyGraph.jsx";

export default function DependenciesPage({ showToast }) {
  const [tasks, setTasks] = useState([]);
  const [edges, setEdges] = useState([]);
  const [taskId, setTaskId] = useState("");
  const [dependsOnId, setDependsOnId] = useState("");
  const [showIsolated, setShowIsolated] = useState(false);
  const [loading, setLoading] = useState(true);
  const [submitting, setSubmitting] = useState(false);
  const [error, setError] = useState("");

  const syncSelection = (nextTasks) => {
    setTaskId((current) => {
      if (current && nextTasks.some((t) => String(t.id) === current))
        return current;
      return nextTasks[0] ? String(nextTasks[0].id) : "";
    });
    setDependsOnId((current) => {
      if (current && nextTasks.some((t) => String(t.id) === current))
        return current;
      return nextTasks[1] ? String(nextTasks[1].id) : "";
    });
  };

  const loadGraph = useCallback(async () => {
    setLoading(true);
    try {
      const [nextTasks, nextEdges] = await Promise.all([
        getTasks(),
        getDependencies(),
      ]);
      setTasks(nextTasks);
      setEdges(nextEdges);
      syncSelection(nextTasks);
    } catch (err) {
      setError(err.message || "Не удалось загрузить зависимости");
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    let active = true;
    Promise.all([getTasks(), getDependencies()])
      .then(([nextTasks, nextEdges]) => {
        if (!active) return;
        setTasks(nextTasks);
        setEdges(nextEdges);
        syncSelection(nextTasks);
      })
      .catch((err) => {
        if (active) setError(err.message || "Не удалось загрузить зависимости");
      })
      .finally(() => {
        if (active) setLoading(false);
      });
    return () => {
      active = false;
    };
  }, []);

  const handleAdd = async (event) => {
    event.preventDefault();
    setError("");
    if (!taskId || !dependsOnId || taskId === dependsOnId) {
      setError("Выберите две разные задачи для создания связи.");
      return;
    }
    setSubmitting(true);
    try {
      await addDependency(Number(taskId), Number(dependsOnId));
      showToast("Зависимость добавлена", "success");
      await loadGraph();
    } catch (err) {
      setError(err.message || "Не удалось добавить зависимость");
    } finally {
      setSubmitting(false);
    }
  };

  const handleTaskIdChange = (nextTaskId) => {
    setTaskId(nextTaskId);
    if (nextTaskId === dependsOnId) {
      const other = tasks.find((task) => String(task.id) !== nextTaskId);
      setDependsOnId(other ? String(other.id) : "");
    }
  };

  const handleRemove = async (edge) => {
    const label = (id) => {
      const task = tasks.find((item) => item.id === id);
      return task ? `#${id} «${task.name}»` : `#${id}`;
    };
    if (!window.confirm(`Удалить связь ${label(edge.dependsOnId)} → ${label(edge.taskId)}?`)) return;
    setError("");
    setSubmitting(true);
    try {
      await removeDependency(edge.taskId, edge.dependsOnId);
      showToast("Зависимость удалена", "success");
      await loadGraph();
    } catch (err) {
      setError(err.message || "Не удалось удалить зависимость");
    } finally {
      setSubmitting(false);
    }
  };

  const taskNames = useMemo(
    () => new Map(tasks.map((task) => [task.id, task.name])),
    [tasks],
  );

  const graphTasks = useMemo(() => {
    if (showIsolated) return tasks;
    const connectedIds = new Set();
    edges.forEach((edge) => {
      connectedIds.add(edge.taskId);
      connectedIds.add(edge.dependsOnId);
    });
    return tasks.filter((task) => connectedIds.has(task.id));
  }, [tasks, edges, showIsolated]);

  return (
    <div className="flex flex-col gap-5">
      <PageHeader
        title="Зависимости"
        subtitle="Связи между задачами и проверка циклов"
      />

      {error && (
        <div
          role="alert"
          aria-live="assertive"
          className="bg-danger-bg border border-danger/30 text-danger rounded-xl px-4 py-3 text-sm"
        >
          <strong>Ошибка:</strong> {error}
        </div>
      )}

      <section className="bg-surface border border-border rounded-xl p-4 sm:p-5">
        <div className="flex items-baseline justify-between gap-2 flex-wrap mb-3">
          <h2 className="text-sm font-semibold text-ink">Добавить связь</h2>
          <span className="text-xs text-ink-muted">
            Сначала выполняется B, затем A
          </span>
        </div>

        <form
          onSubmit={handleAdd}
          className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-[1fr_1fr_auto] gap-3 items-end"
        >
          <label className="flex flex-col gap-1 min-w-0">
            <span className="text-xs font-medium text-ink-muted">Задача A</span>
            <select
              value={taskId}
              onChange={(event) => handleTaskIdChange(event.target.value)}
              required
              disabled={tasks.length === 0}
              className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
            >
              <option value="" disabled>
                Выберите задачу
              </option>
              {tasks.map((task) => (
                <option key={task.id} value={task.id}>
                  #{task.id} · {task.name}
                </option>
              ))}
            </select>
          </label>

          <label className="flex flex-col gap-1 min-w-0">
            <span className="text-xs font-medium text-ink-muted">
              Зависит от задачи B
            </span>
            <select
              value={dependsOnId}
              onChange={(event) => setDependsOnId(event.target.value)}
              required
              disabled={tasks.length < 2}
              className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
            >
              <option value="" disabled>
                Выберите задачу B
              </option>
              {tasks.map((task) => (
                <option
                  key={task.id}
                  value={task.id}
                  disabled={String(task.id) === taskId}
                >
                  #{task.id} · {task.name}
                </option>
              ))}
            </select>
          </label>

          <button
            type="submit"
            disabled={submitting || tasks.length < 2}
            className="h-9 px-4 rounded-lg text-sm font-medium bg-accent text-white hover:bg-accent-hover disabled:opacity-50 transition-colors"
          >
            {submitting ? "Сохранение…" : "Добавить"}
          </button>
        </form>

        {tasks.length < 2 && (
          <p className="text-xs text-ink-muted mt-2.5">
            Для создания зависимости нужно минимум две задачи.
          </p>
        )}
      </section>

      <section className="bg-surface border border-border rounded-xl p-4 sm:p-5 flex flex-col gap-4">
        <div className="flex items-center justify-between gap-3 flex-wrap">
          <h2 className="text-sm font-semibold text-ink">Граф зависимостей</h2>
          <label className="inline-flex items-center gap-2 text-sm text-ink-muted cursor-pointer select-none">
            <input
              type="checkbox"
              checked={showIsolated}
              onChange={(event) => setShowIsolated(event.target.checked)}
              className="w-4 h-4 accent-accent rounded"
            />
            <span>Показать задачи без связей</span>
          </label>
        </div>

        {loading ? (
          <div className="py-10 text-center text-sm text-ink-muted">
            Загрузка графа…
          </div>
        ) : graphTasks.length === 0 ? (
          <EmptyState
            icon={GitFork}
            title={
              tasks.length === 0 ? "Нет задач" : "Нет связей между задачами"
            }
            description={
              tasks.length === 0
                ? "Добавьте задачи, чтобы построить граф зависимостей."
                : "Добавьте зависимость выше или отметьте «Показать задачи без связей»."
            }
          />
        ) : (
          <DependencyGraph tasks={graphTasks} edges={edges} />
        )}

        {edges.length > 0 && (
          <div className="pt-2 border-t border-border">
            <h3 className="text-xs font-medium text-ink-muted mb-2">
              Существующие связи ({edges.length})
            </h3>
            <ul className="divide-y divide-border border border-border rounded-lg overflow-hidden">
              {edges.map((edge) => {
                const sourceName =
                  taskNames.get(edge.dependsOnId) ||
                  `Задача #${edge.dependsOnId}`;
                const targetName =
                  taskNames.get(edge.taskId) || `Задача #${edge.taskId}`;
                return (
                  <li
                    key={`${edge.taskId}:${edge.dependsOnId}`}
                    className="flex items-center justify-between gap-3 px-3.5 py-2.5 text-sm bg-surface hover:bg-surface-soft/55 transition-colors"
                  >
                    <span className="min-w-0 truncate text-ink">
                      <span className="text-ink-muted tabular-nums">
                        #{edge.dependsOnId}
                      </span>{" "}
                      {sourceName}{" "}
                      <span className="text-accent mx-1" aria-hidden="true">
                        →
                      </span>{" "}
                      <span className="text-ink-muted tabular-nums">
                        #{edge.taskId}
                      </span>{" "}
                      {targetName}
                    </span>
                    <button
                      type="button"
                      disabled={submitting}
                      onClick={() => handleRemove(edge)}
                      title="Удалить связь"
                      aria-label={`Удалить связь #${edge.dependsOnId} → #${edge.taskId}`}
                      className="w-8 h-8 rounded-lg flex items-center justify-center text-ink-muted hover:text-danger hover:bg-danger-bg disabled:opacity-50 shrink-0 transition-colors"
                    >
                      <Trash2 size={15} aria-hidden="true" />
                    </button>
                  </li>
                );
              })}
            </ul>
          </div>
        )}
      </section>
    </div>
  );
}
