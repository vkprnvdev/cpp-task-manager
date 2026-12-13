import { plural } from './plural.js'

function parseIsoDate(isoDate) {
  if (typeof isoDate !== 'string') return null
  const match = /^(\d{4})-(\d{2})-(\d{2})$/.exec(isoDate.trim())
  if (!match) return null

  const year = Number(match[1])
  const month = Number(match[2])
  const day = Number(match[3])
  const date = new Date(year, month - 1, day)

  if (
    date.getFullYear() !== year ||
    date.getMonth() !== month - 1 ||
    date.getDate() !== day
  ) {
    return null
  }

  return { year: match[1], month: match[2], day: match[3] }
}

export function formatDate(isoDate) {
  const parts = parseIsoDate(isoDate)
  if (!parts) return '—'
  return `${parts.day}.${parts.month}.${parts.year}`
}

export function isOverdue(isoDate, completed) {
  if (completed) return false
  const parts = parseIsoDate(isoDate)
  if (!parts) return false

  const now = new Date()
  const today = [
    String(now.getFullYear()),
    String(now.getMonth() + 1).padStart(2, '0'),
    String(now.getDate()).padStart(2, '0'),
  ].join('-')

  return `${parts.year}-${parts.month}-${parts.day}` < today
}

// Whole calendar days from today to the deadline; negative means the deadline has passed
function daysUntil(parts) {
  const now = new Date()
  const today = Date.UTC(now.getFullYear(), now.getMonth(), now.getDate())
  const deadline = Date.UTC(Number(parts.year), Number(parts.month) - 1, Number(parts.day))
  return Math.round((deadline - today) / 86400000)
}

export function formatDeadlineHint(isoDate, completed) {
  if (completed) return ''
  const parts = parseIsoDate(isoDate)
  if (!parts) return ''

  const days = daysUntil(parts)
  if (days === 0) return 'сегодня'
  if (days === 1) return 'завтра'
  if (days > 1) return `через ${days} ${plural(days, ['день', 'дня', 'дней'])}`
  const late = -days
  return `просрочено на ${late} ${plural(late, ['день', 'дня', 'дней'])}`
}
