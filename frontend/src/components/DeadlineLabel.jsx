import { Calendar } from 'lucide-react'
import { formatDate, formatDeadlineHint, isOverdue } from '../utils/formatDate.js'

export default function DeadlineLabel({ deadline, completed }) {
  const overdue = isOverdue(deadline, completed)
  const hint = formatDeadlineHint(deadline, completed)

  return (
    <span
      className={`inline-flex items-center gap-1 text-xs tabular-nums whitespace-nowrap ${
        overdue ? 'text-priority-high font-medium' : 'text-ink-muted'
      }`}
      title={overdue ? 'Дедлайн просрочен' : 'Дедлайн'}
    >
      <Calendar size={13} aria-hidden="true" />
      <span>{formatDate(deadline)}</span>
      {hint && <span className={overdue ? '' : 'text-ink-subtle'}>· {hint}</span>}
    </span>
  )
}
