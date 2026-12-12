export const API_BASE = '/api'

export async function getApiError(response, fallback = 'Ошибка запроса') {
  const payload = await response.json().catch(() => null)
  return payload?.error || (fallback + ' (HTTP ' + response.status + ')')
}

export async function requestJson(path, options) {
  const response = await fetch(API_BASE + path, options)
  if (!response.ok) throw new Error(await getApiError(response))
  if (response.status === 204) return null
  return response.json()
}
