import { Check } from "lucide-react";
import DeadlineLabel from "../DeadlineLabel.jsx";
import PriorityBadge from "../PriorityBadge.jsx";

// The first unfinished task in the server's recommended order: everything it depends on is already done
export default function NextTaskCard({ task, onComplete }) {
  if (!task) return null;

  return (
    <section
      aria-label="Рекомендуется к выполнению"
      className="bg-accent-soft border border-accent/20 rounded-xl px-4 py-3.5 flex flex-col sm:flex-row sm:items-center justify-between gap-3"
    >
      <div className="min-w-0">
        <p className="text-xs font-medium text-accent">Рекомендуется к выполнению</p>
        <p className="mt-1 flex items-center gap-2 flex-wrap">
          <span className="text-xs text-ink-subtle tabular-nums">#{task.id}</span>
          <span className="text-[15px] font-medium text-ink break-words">
            {task.name}
          </span>
        </p>
      </div>

      <div className="flex items-center gap-2.5 shrink-0">
        <PriorityBadge priority={task.priority} />
        <DeadlineLabel deadline={task.deadline} completed={task.status} />
        <button
          type="button"
          onClick={() => onComplete(task)}
          className="inline-flex items-center gap-1.5 h-8 px-3 rounded-lg text-sm font-medium bg-accent text-white hover:bg-accent-hover transition-colors"
        >
          <Check size={15} aria-hidden="true" />
          <span>Выполнено</span>
        </button>
      </div>
    </section>
  );
}
