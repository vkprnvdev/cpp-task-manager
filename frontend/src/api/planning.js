import { requestJson, withQuery } from './client.js'

export function getDependencies() {
  return requestJson('/dependencies')
}

export function addDependency(taskId, dependsOnId) {
  return requestJson('/dependencies', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ taskId, dependsOnId }),
  })
}

export function removeDependency(taskId, dependsOnId) {
  return requestJson(withQuery('/dependencies', { taskId, dependsOnId }), {
    method: 'DELETE',
  })
}

export function getRecommendations() {
  return requestJson('/recommendations')
}

export function getStats() {
  return requestJson('/stats')
}
