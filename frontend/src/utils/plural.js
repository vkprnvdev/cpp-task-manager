// Russian picks the word form by the last digits: 1 день, 2 дня, 5 дней, 11 дней, 21 день
export function plural(count, [one, few, many]) {
  const mod100 = Math.abs(count) % 100
  const mod10 = mod100 % 10
  if (mod100 >= 11 && mod100 <= 14) return many
  if (mod10 === 1) return one
  if (mod10 >= 2 && mod10 <= 4) return few
  return many
}
