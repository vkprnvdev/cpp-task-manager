import { Calendar } from 'lucide-react'
import { formatDate, formatDeadlineHint, isOverdue } from '../utils/formatDate.js'

export default function DeadlineLabel({ deadline, completed }) {
  const overdue = isOverdue(deadline, completed)
  const hint = formatDeadlineHint(deadline, completed)

  return (
    <span
      className={`inline-flex flex-wrap items-center gap-x-1 gap-y-0.5 text-xs tabular-nums ${
        overdue ? 'text-priority-high font-medium' : 'text-ink-muted'
      }`}
      title={overdue ? 'Дедлайн просрочен' : 'Дедлайн'}
    >
      <Calendar size={13} aria-hidden="true" />
      <span className="whitespace-nowrap">{formatDate(deadline)}</span>
      {hint && (
        <span className={`whitespace-nowrap ${overdue ? '' : 'text-ink-subtle'}`}>· {hint}</span>
      )}
    </span>
  )
}
