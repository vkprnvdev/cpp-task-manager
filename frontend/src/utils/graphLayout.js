const PADDING = 20
const GAP_X = 16
const GAP_Y = 52
const MIN_NODE_WIDTH = 148
const MAX_NODE_WIDTH = 240
const LINE_HEIGHT = 17
const CHAR_WIDTH = 7.3
const MAX_LINES = 4

// Splits a task name into lines that fit the node, so long names are not cut after a few words
export function wrapLabel(text, maxChars, maxLines = MAX_LINES) {
  // A word that does not fit even into the right padding of the node (a link, letters
  // without spaces) is cut into pieces that join without a space; otherwise it runs past the frame
  const tokens = []
  text
    .split(/\s+/)
    .filter(Boolean)
    .forEach((word) => {
      if (word.length <= maxChars + 1) {
        tokens.push({ text: word, glued: false })
        return
      }
      for (let start = 0; start < word.length; start += maxChars) {
        tokens.push({ text: word.slice(start, start + maxChars), glued: start > 0 })
      }
    })

  const lines = []
  let current = ''
  tokens.forEach(({ text: piece, glued }) => {
    const candidate = current ? `${current}${glued ? '' : ' '}${piece}` : piece
    if (candidate.length <= maxChars || !current) {
      current = candidate
    } else {
      lines.push(current)
      current = piece
    }
  })
  if (current) lines.push(current)

  if (lines.length <= maxLines) return lines
  const kept = lines.slice(0, maxLines)
  const last = kept[maxLines - 1]
  kept[maxLines - 1] = `${last.slice(0, Math.max(1, maxChars - 1)).trimEnd()}…`
  return kept
}

// Layers go from top to bottom: a long chain grows down the page instead of sideways
export function buildGraphLayout(tasks, edges, availableWidth = 800) {
  const ids = tasks.map((task) => task.id)
  const validIds = new Set(ids)
  const outgoing = new Map(ids.map((id) => [id, []]))
  const incoming = new Map(ids.map((id) => [id, []]))
  const indegree = new Map(ids.map((id) => [id, 0]))
  const layers = new Map(ids.map((id) => [id, 0]))
  const validEdges = edges.filter(
    (edge) => validIds.has(edge.taskId) && validIds.has(edge.dependsOnId),
  )

  validEdges.forEach((edge) => {
    outgoing.get(edge.dependsOnId).push(edge.taskId)
    incoming.get(edge.taskId).push(edge.dependsOnId)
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
  const layerKeys = Array.from(groups.keys()).sort((a, b) => a - b)

  // Put each task under the tasks it waits for (average of their columns): fewer crossing arrows
  const column = new Map()
  layerKeys.forEach((layer) => {
    const group = groups.get(layer)
    const weight = (id) => {
      const parents = incoming.get(id).filter((parent) => column.has(parent))
      if (parents.length === 0) return Number.POSITIVE_INFINITY
      return parents.reduce((sum, parent) => sum + column.get(parent), 0) / parents.length
    }
    group.sort((a, b) => weight(a) - weight(b) || a - b)
    group.forEach((id, index) => column.set(id, (index + 0.5) / group.length))
  })

  const maxRow = Math.max(1, ...layerKeys.map((layer) => groups.get(layer).length))
  const fitted = Math.floor((availableWidth - PADDING * 2 - (maxRow - 1) * GAP_X) / maxRow)
  const nodeWidth = Math.max(MIN_NODE_WIDTH, Math.min(MAX_NODE_WIDTH, fitted))
  const maxChars = Math.floor((nodeWidth - 24) / CHAR_WIDTH)

  const labels = new Map(
    tasks.map((task) => [task.id, wrapLabel(task.name, maxChars)]),
  )
  const maxLines = Math.max(1, ...Array.from(labels.values()).map((lines) => lines.length))
  const nodeHeight = 38 + maxLines * LINE_HEIGHT

  const contentWidth = maxRow * nodeWidth + (maxRow - 1) * GAP_X
  const positions = new Map()
  layerKeys.forEach((layer, row) => {
    const group = groups.get(layer)
    const rowWidth = group.length * nodeWidth + (group.length - 1) * GAP_X
    const startX = PADDING + (contentWidth - rowWidth) / 2
    group.forEach((id, index) => {
      positions.set(id, {
        x: startX + index * (nodeWidth + GAP_X),
        y: PADDING + row * (nodeHeight + GAP_Y),
      })
    })
  })

  return {
    positions,
    labels,
    lineHeight: LINE_HEIGHT,
    nodeWidth,
    nodeHeight,
    width: PADDING * 2 + contentWidth,
    height:
      PADDING * 2 + layerKeys.length * nodeHeight + Math.max(0, layerKeys.length - 1) * GAP_Y,
    edges: validEdges,
  }
}
