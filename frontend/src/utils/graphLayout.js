export function buildGraphLayout(tasks, edges) {
  const nodeWidth = 232
  const nodeHeight = 76
  const gapX = 84
  const gapY = 24
  const padding = 24

  const ids = tasks.map((task) => task.id)
  const validIds = new Set(ids)
  const outgoing = new Map(ids.map((id) => [id, []]))
  const indegree = new Map(ids.map((id) => [id, 0]))
  const layers = new Map(ids.map((id) => [id, 0]))
  const validEdges = edges.filter(
    (edge) => validIds.has(edge.taskId) && validIds.has(edge.dependsOnId),
  )

  validEdges.forEach((edge) => {
    outgoing.get(edge.dependsOnId).push(edge.taskId)
    indegree.set(edge.taskId, indegree.get(edge.taskId) + 1)
  })

  const queue = ids.filter((id) => indegree.get(id) === 0).sort((a, b) => a - b)
  while (queue.length > 0) {
    const current = queue.shift()
    outgoing.get(current).forEach((next) => {
      layers.set(next, Math.max(layers.get(next), layers.get(current) + 1))
      indegree.set(next, indegree.get(next) - 1)
      if (indegree.get(next) === 0) {
        queue.push(next)
        queue.sort((a, b) => a - b)
      }
    })
  }

  const groups = new Map()
  ids.forEach((id) => {
    const layer = layers.get(id) || 0
    if (!groups.has(layer)) groups.set(layer, [])
    groups.get(layer).push(id)
  })
  groups.forEach((group) => group.sort((a, b) => a - b))

  const positions = new Map()
  Array.from(groups.keys())
    .sort((a, b) => a - b)
    .forEach((layer) => {
      groups.get(layer).forEach((id, index) => {
        positions.set(id, {
          x: padding + layer * (nodeWidth + gapX),
          y: padding + index * (nodeHeight + gapY),
        })
      })
    })

  const maxRows = Math.max(
    1,
    ...Array.from(groups.values()).map((group) => group.length),
  )
  const maxLayer = Math.max(0, ...Array.from(groups.keys()))

  return {
    positions,
    nodeWidth,
    nodeHeight,
    width: padding * 2 + (maxLayer + 1) * nodeWidth + maxLayer * gapX,
    height: padding * 2 + maxRows * nodeHeight + Math.max(0, maxRows - 1) * gapY,
    edges: validEdges,
  }
}
