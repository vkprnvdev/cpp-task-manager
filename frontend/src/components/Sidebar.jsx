import {
  BarChart3,
  GitFork,
  ListOrdered,
  ListTodo,
} from "lucide-react";
import Logo from "./Logo.jsx";

const NAV_ITEMS = [
  { id: "tasks", label: "Задачи", icon: ListTodo },
  { id: "recommendations", label: "План выполнения", icon: ListOrdered },
  { id: "dependencies", label: "Зависимости", icon: GitFork },
  { id: "stats", label: "Статистика", icon: BarChart3 },
];

export default function Sidebar({ activePage, onNavigate, activeCount }) {
  return (
    <aside className="bg-sidebar border-b border-border px-4 py-3 flex flex-col gap-3 min-[860px]:sticky min-[860px]:top-0 min-[860px]:h-screen min-[860px]:overflow-y-auto min-[860px]:w-[260px] min-[860px]:shrink-0 min-[860px]:border-b-0 min-[860px]:border-r min-[860px]:px-4 min-[860px]:py-6 min-[860px]:gap-7">
      <div className="flex items-center justify-between gap-2 px-1">
        <Logo />
        {activeCount !== null && (
          <span
            className="inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full text-sm font-medium bg-surface-soft text-ink-muted tabular-nums shrink-0"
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
              className={`flex items-center gap-3 px-3 py-2.5 rounded-lg text-[15px] whitespace-nowrap transition-colors ${
                isActive
                  ? "bg-accent-soft text-accent font-medium"
                  : "text-ink-muted hover:bg-surface-soft hover:text-ink"
              }`}
            >
              <Icon size={19} className="shrink-0" aria-hidden="true" />
              <span>{item.label}</span>
            </button>
          );
        })}
      </nav>
    </aside>
  );
}
