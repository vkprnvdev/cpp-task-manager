function getPriorityClass(priority) {
  if (priority >= 8) return 'bg-priority-high-bg text-priority-high'
  if (priority >= 4) return 'bg-priority-medium-bg text-priority-medium'
  return 'bg-priority-low-bg text-priority-low'
}

export default function PriorityBadge({ priority }) {
  return (
    <span
      className={`inline-flex items-center justify-center min-w-[26px] px-2 py-0.5 rounded-md text-xs font-medium tabular-nums ${getPriorityClass(priority)}`}
      title={`Приоритет ${priority}`}
    >
      {priority}
    </span>
  )
}
