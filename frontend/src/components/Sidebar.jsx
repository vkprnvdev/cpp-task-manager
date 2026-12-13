import {
  BarChart3,
  CheckCircle2,
  GitFork,
  ListOrdered,
  ListTodo,
} from "lucide-react";

const NAV_ITEMS = [
  { id: "tasks", label: "Задачи", icon: ListTodo },
  { id: "recommendations", label: "План выполнения", icon: ListOrdered },
  { id: "dependencies", label: "Зависимости", icon: GitFork },
  { id: "stats", label: "Статистика", icon: BarChart3 },
];

export default function Sidebar({ activePage, onNavigate, activeCount }) {
  return (
    <aside className="bg-sidebar border-b border-border px-4 py-3 flex flex-col gap-3 min-[860px]:sticky min-[860px]:top-0 min-[860px]:h-screen min-[860px]:overflow-y-auto min-[860px]:w-[236px] min-[860px]:shrink-0 min-[860px]:border-b-0 min-[860px]:border-r min-[860px]:px-3.5 min-[860px]:py-5 min-[860px]:gap-5">
      <div className="flex items-center justify-between gap-2 px-1">
        <div className="flex items-center gap-2 min-w-0">
          <CheckCircle2
            size={18}
            className="text-accent shrink-0"
            aria-hidden="true"
          />
          <span className="text-[15px] font-semibold tracking-tight text-ink truncate">
            Task Manager
          </span>
        </div>
        {activeCount !== null && (
          <span
            className="inline-flex items-center gap-1 px-2 py-0.5 rounded-full text-xs font-medium bg-surface-soft text-ink-muted tabular-nums shrink-0"
            title="Активные задачи"
          >
            {activeCount}
          </span>
        )}
      </div>

      <nav
        className="flex items-center gap-1 overflow-x-auto min-[860px]:flex-col min-[860px]:items-stretch min-[860px]:overflow-visible"
        aria-label="Основная навигация"
      >
        {NAV_ITEMS.map((item) => {
          const Icon = item.icon;
          const isActive = activePage === item.id;
          return (
            <button
              key={item.id}
              type="button"
              onClick={() => onNavigate(item.id)}
              aria-current={isActive ? "page" : undefined}
              className={`flex items-center gap-2.5 px-3 py-2 rounded-lg text-sm whitespace-nowrap transition-colors ${
                isActive
                  ? "bg-accent-soft text-accent font-medium"
                  : "text-ink-muted hover:bg-surface-soft hover:text-ink"
              }`}
            >
              <Icon size={17} className="shrink-0" aria-hidden="true" />
              <span>{item.label}</span>
            </button>
          );
        })}
      </nav>
    </aside>
  );
}
