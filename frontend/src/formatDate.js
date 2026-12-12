// The server stores dates as YYYY-MM-DD; tables show the familiar DD.MM.YYYY
export function formatDate(isoDate) {
  if (!isoDate) return '—'
  const [year, month, day] = isoDate.split('-')
  return `${day}.${month}.${year}`
}
