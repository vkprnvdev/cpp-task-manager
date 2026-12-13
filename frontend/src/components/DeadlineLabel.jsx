import { Calendar } from 'lucide-react'
import { formatDate, formatDeadlineHint, isOverdue } from '../utils/formatDate.js'

export default function DeadlineLabel({ deadline, completed }) {
  const overdue = isOverdue(deadline, completed)
  const hint = formatDeadlineHint(deadline, completed)

  return (
    // On a phone the hint goes to its own line without the hyphen: a hyphen at the start
    // of a line reads like a list bullet
    <span
      className={`inline-flex flex-col items-start gap-0.5 sm:flex-row sm:flex-wrap sm:items-center sm:gap-x-1 text-xs tabular-nums ${
        overdue ? 'text-priority-high font-medium' : 'text-ink-muted'
      }`}
      title={overdue ? 'Дедлайн просрочен' : 'Дедлайн'}
    >
      <span className="inline-flex items-center gap-1 whitespace-nowrap">
        <Calendar size={13} aria-hidden="true" />
        {formatDate(deadline)}
      </span>
      {hint && (
        <span className={`whitespace-nowrap ${overdue ? '' : 'text-ink-subtle'}`}>
          <span className="hidden sm:inline">- </span>
          {hint}
        </span>
      )}
    </span>
  )
}
