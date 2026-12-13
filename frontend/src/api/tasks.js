import { API_BASE, getApiError, requestJson, withQuery } from './client.js'

export function getTasks() {
  return requestJson('/tasks')
}

export function createTask(payload) {
  return requestJson('/tasks', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(payload),
  })
}

export function updateTask(id, payload) {
  return requestJson(`/tasks/${id}`, {
    method: 'PUT',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(payload),
  })
}

export function deleteTask(id) {
  return requestJson(`/tasks/${id}`, { method: 'DELETE' })
}

export function importTasks(format, content) {
  return requestJson('/tasks/import', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ format, content }),
  })
}

export async function exportTasks(format) {
  const response = await fetch(withQuery(`${API_BASE}/tasks/export`, { format }))
  if (!response.ok) {
    throw new Error(await getApiError(response, 'Ошибка экспорта'))
  }
  const blob = await response.blob()
  const url = URL.createObjectURL(blob)
  const link = document.createElement('a')
  link.href = url
  link.download = `tasks.${format}`
  document.body.appendChild(link)
  link.click()
  link.remove()
  URL.revokeObjectURL(url)
}

export function getSortedTasks({ method, field, direction }) {
  return requestJson(withQuery('/tasks/sorted', { method, field, direction }))
}

export function searchTasks(query) {
  return requestJson(withQuery('/tasks/search', { q: query }))
}

export async function getTaskById(id) {
  const response = await fetch(withQuery(`${API_BASE}/tasks/by-id`, { id }))
  // 404 is treated as an empty result so the UI shows a calm "not found" state
  if (response.status === 404) return null
  if (!response.ok) {
    throw new Error(await getApiError(response, 'Ошибка поиска задачи'))
  }
  return response.json()
}

export function filterTasks(filters) {
  return requestJson(withQuery('/tasks/filter', filters))
}

export function getTopNTasks(n, method) {
  return requestJson(withQuery('/tasks/top-n', { n, method }))
}
