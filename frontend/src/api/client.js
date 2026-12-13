import { translateError } from './errors.js'

export const API_BASE = '/api'

export async function getApiError(response, fallback = 'Ошибка запроса') {
  const payload = await response.json().catch(() => null)
  return payload?.error ? translateError(payload.error) : `${fallback} (HTTP ${response.status})`
}

export async function requestJson(path, options) {
  const response = await fetch(API_BASE + path, options)
  if (!response.ok) {
    const error = new Error(await getApiError(response))
    error.status = response.status
    throw error
  }
  if (response.status === 204) return null
  const text = await response.text()
  return text ? JSON.parse(text) : null
}

export function withQuery(path, values = {}) {
  const query = new URLSearchParams()
  Object.entries(values).forEach(([key, value]) => {
    if (value !== '' && value !== null && value !== undefined) {
      query.set(key, String(value))
    }
  })
  const suffix = query.toString()
  return suffix ? `${path}?${suffix}` : path
}
