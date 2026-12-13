import { useCallback, useEffect, useMemo, useState } from "react";
import { ClipboardList, Plus, SearchX, X } from "lucide-react";
import { getDependencies, getRecommendations } from "../api/planning.js";
import {
  createTask,
  deleteTask,
  exportTasks,
  filterTasks,
  getSortedTasks,
  getTaskById,
  getTasks,
  getTopNTasks,
  importTasks,
  searchTasks,
  updateTask,
} from "../api/tasks.js";
import EmptyState from "../components/EmptyState.jsx";
import NextTaskCard from "../components/tasks/NextTaskCard.jsx";
import PageHeader from "../components/PageHeader.jsx";
import ImportExportMenu from "../components/tasks/ImportExportMenu.jsx";
import TaskFilterPanel from "../components/tasks/TaskFilterPanel.jsx";
import TaskModal from "../components/tasks/TaskModal.jsx";
import TaskRow from "../components/tasks/TaskRow.jsx";
import TaskToolbar from "../components/tasks/TaskToolbar.jsx";
import { isOverdue } from "../utils/formatDate.js";
import { plural } from "../utils/plural.js";

const EMPTY_FILTERS = {
  status: "",
  minPriority: "",
  maxPriority: "",
  deadlineFrom: "",
  deadlineTo: "",
  tag: "",
};

const DEFAULT_SORT = {
  method: "quick",
  field: "priority",
  direction: "desc",
};

const FIELD_LABELS = {
  priority: "приоритету",
  deadline: "дедлайну",
  name: "названию",
};

const METHOD_LABELS = {
  quick: "быстрая (Quick Sort)",
  merge: "слиянием (Merge Sort)",
  insertion: "вставками (Insertion Sort)",
};

// Counts come from the full list, not the filtered view, so the header always describes all tasks
function formatSummary(tasks) {
  if (tasks.length === 0) return "Пока нет задач";
  const active = tasks.filter((task) => !task.status).length;
  const overdue = tasks.filter((task) => isOverdue(task.deadline, task.status)).length;
  const done = tasks.length - active;
  const parts = [`${active} ${plural(active, ["активная", "активные", "активных"])}`];
  if (overdue > 0) {
    parts.push(`${overdue} ${plural(overdue, ["просрочена", "просрочены", "просрочено"])}`);
  }
  parts.push(`${done} ${plural(done, ["выполнена", "выполнены", "выполнено"])}`);
  return parts.join(" · ");
}

function countFilledFilters(filters) {
  return Object.values(filters).filter((value) => value !== "").length;
}

function formatModeBanner(
  viewMode,
  sortConfig,
  activeSearch,
  appliedFilters,
  topNConfig,
) {
  if (viewMode === "sorted") {
    const dir = sortConfig.direction === "asc" ? "возр." : "убыв.";
    return `Сортировка: по ${FIELD_LABELS[sortConfig.field]} (${dir}) · ${METHOD_LABELS[sortConfig.method]}`;
  }
  if (viewMode === "search") {
    return `Поиск по названию: «${activeSearch.value}»`;
  }
  if (viewMode === "by-id") {
    return `Поиск по ID: #${activeSearch.value}`;
  }
  if (viewMode === "filter") {
    const count = countFilledFilters(appliedFilters);
    return count > 0
      ? `Фильтры: ${count} ${plural(count, ["условие", "условия", "условий"])}`
      : "Фильтры: без ограничений";
  }
  if (viewMode === "top-n") {
    const method =
      topNConfig.method === "bst" ? "дерево поиска (BST)" : "полная сортировка (Sort)";
    return `Топ-${topNConfig.n} задач · ${method}`;
  }
  return "";
}

export default function TasksPage({ showToast, onActiveCountSync }) {
  const [tasks, setTasks] = useState([]);
  const [allTasks, setAllTasks] = useState([]);
  const [edges, setEdges] = useState([]);
  const [plan, setPlan] = useState([]);
  const [loading, setLoading] = useState(true);
  const [viewMode, setViewMode] = useState("all");

  const [searchMode, setSearchMode] = useState("name");
  const [searchValue, setSearchValue] = useState("");
  const [activeSearch, setActiveSearch] = useState({ mode: "name", value: "" });

  const [sortConfig, setSortConfig] = useState(DEFAULT_SORT);

  const [filterOpen, setFilterOpen] = useState(false);
  const [filters, setFilters] = useState(EMPTY_FILTERS);
  const [appliedFilters, setAppliedFilters] = useState(EMPTY_FILTERS);

  const [topNOpen, setTopNOpen] = useState(false);
  const [topNConfig, setTopNConfig] = useState({ n: 5, method: "sort" });

  const [modalOpen, setModalOpen] = useState(false);
  const [editingTask, setEditingTask] = useState(null);
  const [submitting, setSubmitting] = useState(false);
  const [importing, setImporting] = useState(false);
  const [exporting, setExporting] = useState(false);

  const fetchByMode = useCallback(
    async (mode, params = {}) => {
      setLoading(true);
      try {
        if (mode === "all") {
          const data = await getTasks();
          setTasks(data);
          setAllTasks(data);
          onActiveCountSync(data.filter((task) => !task.status).length);
        } else if (mode === "sorted") {
          const data = await getSortedTasks(params.sort);
          setTasks(data);
        } else if (mode === "search") {
          const data = await searchTasks(params.query);
          setTasks(data);
        } else if (mode === "by-id") {
          const found = await getTaskById(Number(params.id));
          setTasks(found ? [found] : []);
        } else if (mode === "filter") {
          const data = await filterTasks(params.filters);
          setTasks(data);
        } else if (mode === "top-n") {
          const data = await getTopNTasks(params.topN.n, params.topN.method);
          setTasks(data);
        }
      } catch (err) {
        showToast(err.message || "Ошибка загрузки задач", "error");
      } finally {
        setLoading(false);
      }
    },
    [onActiveCountSync, showToast],
  );

  useEffect(() => {
    let active = true;
    Promise.all([getTasks(), getDependencies(), getRecommendations()])
      .then(([data, dependencyEdges, recommended]) => {
        if (!active) return;
        setTasks(data);
        setAllTasks(data);
        setEdges(dependencyEdges);
        setPlan(recommended);
        onActiveCountSync(data.filter((task) => !task.status).length);
      })
      .catch((err) => {
        if (active) showToast(err.message || "Ошибка загрузки задач", "error");
      })
      .finally(() => {
        if (active) setLoading(false);
      });
    return () => {
      active = false;
    };
  }, [onActiveCountSync, showToast]);

  const blockingByTask = useMemo(() => {
    const tasksById = new Map(allTasks.map((task) => [task.id, task]));
    const map = new Map();
    edges.forEach((edge) => {
      const prereq = tasksById.get(edge.dependsOnId);
      if (prereq && !prereq.status) {
        if (!map.has(edge.taskId)) map.set(edge.taskId, []);
        map.get(edge.taskId).push(prereq);
      }
    });
    return map;
  }, [allTasks, edges]);

  // По ТЗ задачу нельзя выполнить раньше тех, от которых она зависит
  const canComplete = (task) => {
    const blocking = blockingByTask.get(task.id) || [];
    if (blocking.length === 0) return true;
    const list = blocking
      .map((item) => `#${item.id} «${item.name}»`)
      .join(", ");
    showToast(`Сначала выполните: ${list}`, "error");
    return false;
  };

  // Обратный случай: нельзя снять отметку с задачи, от которой зависит уже выполненная
  const canReopen = (task) => {
    const tasksById = new Map(allTasks.map((item) => [item.id, item]));
    const doneDependents = edges
      .filter((edge) => edge.dependsOnId === task.id)
      .map((edge) => tasksById.get(edge.taskId))
      .filter((item) => item && item.status);
    if (doneDependents.length === 0) return true;
    const list = doneDependents
      .map((item) => `#${item.id} «${item.name}»`)
      .join(", ");
    showToast(`Сначала снимите отметку с: ${list}`, "error");
    return false;
  };

  const reloadPlan = () =>
    getRecommendations()
      .then(setPlan)
      .catch(() => {});

  const nextTask = plan.find((task) => !task.status);

  const refreshCurrentView = async (reloadEdges = false) => {
    reloadPlan();
    if (viewMode === "all") {
      await fetchByMode("all");
    } else {
      if (viewMode === "sorted") {
        await fetchByMode("sorted", { sort: sortConfig });
      } else if (viewMode === "search") {
        await fetchByMode("search", { query: activeSearch.value });
      } else if (viewMode === "by-id") {
        await fetchByMode("by-id", { id: activeSearch.value });
      } else if (viewMode === "filter") {
        await fetchByMode("filter", { filters: appliedFilters });
      } else if (viewMode === "top-n") {
        await fetchByMode("top-n", { topN: topNConfig });
      }
      getTasks()
        .then((all) => {
          setAllTasks(all);
          onActiveCountSync(all.filter((task) => !task.status).length);
        })
        .catch(() => {});
    }
    if (reloadEdges) {
      getDependencies()
        .then(setEdges)
        .catch(() => {});
    }
  };

  const resetToAll = () => {
    setViewMode("all");
    setSearchValue("");
    setActiveSearch({ mode: "name", value: "" });
    setFilters(EMPTY_FILTERS);
    setAppliedFilters(EMPTY_FILTERS);
    fetchByMode("all");
  };

  const handleSearchModeChange = (nextMode) => {
    if (nextMode === searchMode) return;
    setSearchMode(nextMode);
    setSearchValue("");
    if (viewMode === "search" || viewMode === "by-id") {
      setViewMode("all");
      setActiveSearch({ mode: nextMode, value: "" });
      fetchByMode("all");
    }
  };

  const handleToggleFilter = () => {
    setFilterOpen((prev) => {
      if (!prev) setTopNOpen(false);
      return !prev;
    });
  };

  const handleToggleTopN = () => {
    setTopNOpen((prev) => {
      if (!prev) setFilterOpen(false);
      return !prev;
    });
  };

  const handleSearchValueChange = (value) => {
    setSearchValue(value);
    if (value === "" && (viewMode === "search" || viewMode === "by-id")) {
      setViewMode("all");
      setActiveSearch({ mode: searchMode, value: "" });
      fetchByMode("all");
    }
  };

  const handleSearchSubmit = () => {
    const trimmed = searchValue.trim();
    if (!trimmed) {
      if (viewMode === "search" || viewMode === "by-id") {
        resetToAll();
      }
      return;
    }

    if (searchMode === "id") {
      const id = Number(trimmed);
      if (!Number.isInteger(id) || id < 1) {
        showToast("Введите положительный ID задачи", "error");
        return;
      }
      setViewMode("by-id");
      setActiveSearch({ mode: "id", value: String(id) });
      fetchByMode("by-id", { id });
    } else {
      setViewMode("search");
      setActiveSearch({ mode: "name", value: trimmed });
      fetchByMode("search", { query: trimmed });
    }
  };

  const handleSearchClear = () => {
    setSearchValue("");
    if (viewMode === "search" || viewMode === "by-id") {
      setViewMode("all");
      setActiveSearch({ mode: searchMode, value: "" });
      fetchByMode("all");
    }
  };

  const handleApplySort = (nextSort) => {
    setSortConfig(nextSort);
    setViewMode("sorted");
    fetchByMode("sorted", { sort: nextSort });
  };

  const handleApplyFilter = () => {
    const nextFilters = { ...filters, tag: filters.tag.trim() };
    setFilters(nextFilters);
    setAppliedFilters(nextFilters);
    setViewMode("filter");
    fetchByMode("filter", { filters: nextFilters });
  };

  const handleResetFilter = () => {
    setFilters(EMPTY_FILTERS);
    setAppliedFilters(EMPTY_FILTERS);
    if (viewMode === "filter") {
      setViewMode("all");
      fetchByMode("all");
    }
  };

  const handleApplyTopN = (n, method) => {
    const nextTopN = { n, method };
    setTopNConfig(nextTopN);
    setViewMode("top-n");
    fetchByMode("top-n", { topN: nextTopN });
  };

  const openCreateModal = () => {
    setEditingTask(null);
    setModalOpen(true);
  };

  const openEditModal = (task) => {
    setEditingTask(task);
    setModalOpen(true);
  };

  const handleSaveTask = async (payload) => {
    if (editingTask && !editingTask.status && payload.status) {
      if (!canComplete(editingTask)) return;
    }
    if (editingTask && editingTask.status && !payload.status) {
      if (!canReopen(editingTask)) return;
    }
    setSubmitting(true);
    try {
      if (editingTask) {
        await updateTask(editingTask.id, payload);
        showToast("Задача обновлена", "success");
      } else {
        await createTask(payload);
        showToast("Задача создана", "success");
      }
      setModalOpen(false);
      await refreshCurrentView();
    } catch (err) {
      showToast(err.message || "Ошибка сохранения", "error");
    } finally {
      setSubmitting(false);
    }
  };

  const handleToggleStatus = async (task) => {
    if (!task.status && !canComplete(task)) return;
    if (task.status && !canReopen(task)) return;
    try {
      await updateTask(task.id, { ...task, status: !task.status });
      await refreshCurrentView();
    } catch (err) {
      showToast(err.message || "Ошибка обновления", "error");
    }
  };

  const handleDeleteTask = async (id) => {
    const task = allTasks.find((item) => item.id === id);
    const links = edges.filter((edge) => edge.taskId === id || edge.dependsOnId === id).length;
    // The server removes the task's links together with it, so the user is warned up front
    const question =
      `Удалить задачу ${task ? `#${id} «${task.name}»` : `#${id}`}?` +
      (links > 0
        ? `\nСвязи с ней тоже удалятся: ${links} ${plural(links, ["связь", "связи", "связей"])}.`
        : "");
    if (!window.confirm(question)) return;
    try {
      await deleteTask(id);
      showToast("Задача удалена", "success");
      await refreshCurrentView(true);
    } catch (err) {
      showToast(err.message || "Ошибка удаления", "error");
    }
  };

  const handleImport = async (file) => {
    setImporting(true);
    try {
      const content = await file.text();
      const isJson = file.name.toLowerCase().endsWith(".json");
      const format = isJson ? "json" : "csv";
      await importTasks(format, content);
      showToast(`${format.toUpperCase()} импортирован`, "success");
      setEdges([]);
      resetToAll();
      reloadPlan();
    } catch (err) {
      showToast(err.message || "Ошибка импорта", "error");
    } finally {
      setImporting(false);
    }
  };

  const handleExport = async (format) => {
    setExporting(true);
    try {
      await exportTasks(format);
    } catch (err) {
      showToast(err.message || "Ошибка экспорта", "error");
    } finally {
      setExporting(false);
    }
  };

  const activeFilterCount =
    viewMode === "filter" ? countFilledFilters(appliedFilters) : 0;
  const modeLabel = formatModeBanner(
    viewMode,
    sortConfig,
    activeSearch,
    appliedFilters,
    topNConfig,
  );

  return (
    <div className="flex flex-col gap-5">
      <PageHeader
        title="Задачи"
        subtitle={loading ? "Загрузка…" : formatSummary(allTasks)}
        actions={
          <>
            <ImportExportMenu
              onImport={handleImport}
              onExport={handleExport}
              importing={importing}
              exporting={exporting}
            />
            <button
              type="button"
              onClick={openCreateModal}
              className="inline-flex items-center gap-1.5 h-9 px-3.5 rounded-lg text-sm font-medium bg-accent text-white hover:bg-accent-hover transition-colors"
            >
              <Plus size={16} aria-hidden="true" />
              <span>Добавить задачу</span>
            </button>
          </>
        }
      />

      <TaskToolbar
        searchMode={searchMode}
        searchValue={searchValue}
        onSearchModeChange={handleSearchModeChange}
        onSearchValueChange={handleSearchValueChange}
        onSearchSubmit={handleSearchSubmit}
        onSearchClear={handleSearchClear}
        sortConfig={sortConfig}
        isSortActive={viewMode === "sorted"}
        onApplySort={handleApplySort}
        onResetSort={resetToAll}
        filterOpen={filterOpen}
        activeFilterCount={activeFilterCount}
        onToggleFilter={handleToggleFilter}
        topNOpen={topNOpen}
        isTopNActive={viewMode === "top-n"}
        topNConfig={topNConfig}
        onToggleTopN={handleToggleTopN}
        onApplyTopN={handleApplyTopN}
      />

      {filterOpen && (
        <TaskFilterPanel
          filters={filters}
          onChange={setFilters}
          onApply={handleApplyFilter}
          onReset={handleResetFilter}
          loading={loading}
        />
      )}

      {viewMode !== "all" && (
        <div className="bg-sidebar border border-border rounded-lg px-3.5 py-2 flex items-center justify-between gap-3 text-sm">
          <span className="text-ink-muted">{modeLabel}</span>
          <button
            type="button"
            onClick={resetToAll}
            className="inline-flex items-center gap-1 text-xs font-medium text-accent hover:text-accent-hover shrink-0"
          >
            <X size={13} aria-hidden="true" />
            <span>Сбросить</span>
          </button>
        </div>
      )}

      {/* The recommendation does not depend on how the list below is sorted or filtered */}
      {!loading && (
        <NextTaskCard task={nextTask} onComplete={handleToggleStatus} />
      )}

      {loading ? (
        <div className="bg-surface border border-border rounded-xl py-12 text-center text-sm text-ink-muted">
          Загрузка задач…
        </div>
      ) : tasks.length === 0 ? (
        viewMode === "by-id" ? (
          <EmptyState
            icon={SearchX}
            title={`Задача с ID ${activeSearch.value} не найдена`}
            description="Проверьте номер ID или вернитесь к полному списку задач."
            action={
              <button
                type="button"
                onClick={resetToAll}
                className="h-8 px-3 rounded-lg text-sm font-medium bg-surface border border-border text-ink hover:bg-surface-soft transition-colors"
              >
                Показать все задачи
              </button>
            }
          />
        ) : viewMode !== "all" ? (
          <EmptyState
            icon={SearchX}
            title="Ничего не найдено"
            description="Попробуйте изменить условия поиска или сбросить активный режим."
            action={
              <button
                type="button"
                onClick={resetToAll}
                className="h-8 px-3 rounded-lg text-sm font-medium bg-surface border border-border text-ink hover:bg-surface-soft transition-colors"
              >
                Сбросить
              </button>
            }
          />
        ) : (
          <EmptyState
            icon={ClipboardList}
            title="Пока нет задач"
            description="Создайте первую задачу или импортируйте список из JSON/CSV."
            action={
              <button
                type="button"
                onClick={openCreateModal}
                className="inline-flex items-center gap-1.5 h-9 px-3.5 rounded-lg text-sm font-medium bg-accent text-white hover:bg-accent-hover transition-colors"
              >
                <Plus size={16} aria-hidden="true" />
                <span>Добавить задачу</span>
              </button>
            }
          />
        )
      ) : (
        <div className="bg-surface border border-border rounded-xl overflow-hidden">
          {tasks.map((task, index) => (
            <TaskRow
              key={task.id}
              task={task}
              rank={viewMode === "top-n" ? index + 1 : undefined}
              onToggleStatus={handleToggleStatus}
              onEdit={openEditModal}
              onDelete={handleDeleteTask}
              blockingTasks={blockingByTask.get(task.id) || []}
            />
          ))}
        </div>
      )}

      <TaskModal
        open={modalOpen}
        task={editingTask}
        blockingTasks={editingTask ? blockingByTask.get(editingTask.id) || [] : []}
        submitting={submitting}
        onClose={() => setModalOpen(false)}
        onSubmit={handleSaveTask}
      />
    </div>
  );
}
