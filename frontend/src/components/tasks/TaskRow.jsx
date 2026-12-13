import { Calendar, Check, Lock, Pencil, Trash2 } from "lucide-react";
import { formatDate, isOverdue } from "../../utils/formatDate.js";
import PriorityBadge from "../PriorityBadge.jsx";

export default function TaskRow({
  task,
  rank,
  blockingTasks = [],
  onToggleStatus,
  onEdit,
  onDelete,
}) {
  const overdue = isOverdue(task.deadline, task.status);
  const blockingLabel = blockingTasks.map((item) => `#${item.id}`).join(", ");
  const blockingTitle = blockingTasks
    .map((item) => `#${item.id} ${item.name}`)
    .join(", ");
  const locked = !task.status && blockingTasks.length > 0;

  return (
    <div className="flex flex-col sm:flex-row sm:items-center justify-between gap-2.5 px-4 py-3 border-b border-border last:border-b-0 hover:bg-surface-soft/55 transition-colors">
      <div className="flex items-start sm:items-center gap-3 min-w-0 flex-1">
        {rank !== undefined && (
          <span className="w-6 text-xs font-semibold text-ink-muted tabular-nums shrink-0 pt-0.5 sm:pt-0">
            {rank}.
          </span>
        )}

        {locked ? (
          <button
            type="button"
            aria-disabled="true"
            aria-label={`Нельзя отметить: сначала выполните ${blockingLabel}`}
            title={`Сначала выполните: ${blockingTitle}`}
            onClick={() => onToggleStatus(task)}
            className="w-5 h-5 rounded-full flex items-center justify-center shrink-0 mt-0.5 sm:mt-0 bg-surface-soft border border-border text-ink-subtle cursor-not-allowed"
          >
            <Lock size={11} strokeWidth={2.25} aria-hidden="true" />
          </button>
        ) : (
          <button
            type="button"
            role="checkbox"
            aria-checked={task.status}
            aria-label={
              task.status ? "Отметить активной" : "Отметить выполненной"
            }
            onClick={() => onToggleStatus(task)}
            className={`w-5 h-5 rounded-full flex items-center justify-center shrink-0 mt-0.5 sm:mt-0 transition-colors ${
              task.status
                ? "bg-done border border-done text-white"
                : "border-[1.5px] border-border-hover hover:border-accent text-transparent hover:text-accent/60"
            }`}
          >
            <Check size={12} strokeWidth={2.5} aria-hidden="true" />
          </button>
        )}

        <div className="min-w-0 flex-1">
          <div className="flex items-center gap-2 flex-wrap">
            <span className="text-xs text-ink-subtle tabular-nums shrink-0">
              #{task.id}
            </span>
            <span
              className={`text-[15px] leading-snug break-words ${
                task.status
                  ? "text-ink-subtle line-through"
                  : "text-ink font-medium"
              }`}
            >
              {task.name}
            </span>
            {!task.status && blockingTasks.length > 0 && (
              <span
                title={`Сначала выполните: ${blockingTitle}`}
                className="inline-flex items-center px-2 py-0.5 rounded-md text-xs bg-surface-soft text-ink-muted border border-border cursor-help"
              >
                Ждёт {blockingLabel}
              </span>
            )}
          </div>

          {task.tags?.length > 0 && (
            <div className="flex flex-wrap gap-1.5 mt-1.5">
              {task.tags.map((tag, idx) => (
                <span
                  key={`${tag}-${idx}`}
                  className="inline-flex items-center px-2 py-0.5 rounded-md text-xs bg-tag-bg text-tag border border-tag-border"
                >
                  {tag}
                </span>
              ))}
            </div>
          )}
        </div>
      </div>

      <div className="flex items-center justify-between sm:justify-end gap-3 pl-8 sm:pl-0 shrink-0">
        <div className="flex items-center gap-2.5">
          <PriorityBadge priority={task.priority} />
          <span
            className={`inline-flex items-center gap-1 text-xs tabular-nums ${
              overdue ? "text-priority-high font-medium" : "text-ink-muted"
            }`}
            title={overdue ? "Дедлайн просрочен" : "Дедлайн"}
          >
            <Calendar size={13} aria-hidden="true" />
            <span>{formatDate(task.deadline)}</span>
          </span>
        </div>

        <div className="flex items-center gap-1">
          <button
            type="button"
            onClick={() => onEdit(task)}
            title="Редактировать"
            aria-label="Редактировать задачу"
            className="w-8 h-8 rounded-lg flex items-center justify-center text-ink-muted hover:text-ink hover:bg-surface-soft transition-colors"
          >
            <Pencil size={15} aria-hidden="true" />
          </button>
          <button
            type="button"
            onClick={() => onDelete(task.id)}
            title="Удалить"
            aria-label="Удалить задачу"
            className="w-8 h-8 rounded-lg flex items-center justify-center text-ink-muted hover:text-danger hover:bg-danger-bg transition-colors"
          >
            <Trash2 size={15} aria-hidden="true" />
          </button>
        </div>
      </div>
    </div>
  );
}
