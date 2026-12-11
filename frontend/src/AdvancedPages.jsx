import { useCallback, useEffect, useMemo, useState } from 'react'

const API_BASE = '/api'

async function getApiError(response, fallback = 'Ошибка запроса') {
  const payload = await response.json().catch(() => null)
  return payload?.error || (fallback + ' (HTTP ' + response.status + ')')
}

async function requestJson(path, options) {
  const response = await fetch(API_BASE + path, options)
  if (!response.ok) throw new Error(await getApiError(response))
  if (response.status === 204) return null
  return response.json()
}

function withQuery(path, values) {
  const query = new URLSearchParams()
  Object.entries(values).forEach(([key, value]) => {
    if (value !== '' && value !== null && value !== undefined) query.set(key, String(value))
  })
  const suffix = query.toString()
  return suffix ? path + '?' + suffix : path
}

function PageHeading({ eyebrow, title, description, action }) {
  return (
    <div className="page-heading">
      <div>
        {eyebrow && <p className="eyebrow">{eyebrow}</p>}
        <h2>{title}</h2>
        {description && <p className="page-description">{description}</p>}
      </div>
      {action}
    </div>
  )
}

function TaskTable({ tasks, emptyText = 'Нет задач для отображения.', numbered = false }) {
  if (!tasks || tasks.length === 0) {
    return <div className="empty-results">{emptyText}</div>
  }

  return (
    <div className="table-container">
      <table>
        <thead>
          <tr>
            <th>{numbered ? '№' : 'ID'}</th>
            <th>Задача</th>
            <th>Приоритет</th>
            <th>Дедлайн</th>
            <th>Статус</th>
            <th>Теги</th>
          </tr>
        </thead>
        <tbody>
          {tasks.map((task, index) => (
            <tr key={task.id}>
              <td className="tabular-nums text-brand-fg-muted">{numbered ? index + 1 : task.id}</td>
              <td className="font-medium">{task.name}</td>
              <td><span className="badge badge-priority">{task.priority}</span></td>
              <td className="text-brand-fg-muted">{task.deadline || '—'}</td>
              <td>
                <span className={'badge ' + (task.status ? 'badge-status-completed' : 'badge-status-pending')}>
                  {task.status ? 'Выполнено' : 'Активно'}
                </span>
              </td>
              <td>
                <div className="tag-list">
                  {(task.tags || []).length === 0
                    ? <span className="text-brand-fg-subtle">—</span>
                    : task.tags.map(tag => <span className="badge badge-tag" key={tag}>{tag}</span>)}
                </div>
              </td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  )
}

function Panel({ title, description, children, className = '' }) {
  return (
    <section className={'card tool-panel ' + className}>
      <div className="panel-heading">
        <div>
          <h3>{title}</h3>
          {description && <p>{description}</p>}
        </div>
      </div>
      <div className="panel-body">{children}</div>
    </section>
  )
}

function ResultPanel({ title, count, children, error, empty }) {
  return (
    <div className="result-panel">
      <div className="result-heading">
        <h4>{title}</h4>
        {Number.isInteger(count) && <span className="result-count">{count}</span>}
      </div>
      {error && <div className="inline-error" role="alert">{error}</div>}
      {children || (empty && <p className="text-brand-fg-muted">{empty}</p>)}
    </div>
  )
}

export function AlgorithmsPage() {
  const [sort, setSort] = useState({ method: 'quick', field: 'priority', direction: 'asc' })
  const [sortedTasks, setSortedTasks] = useState([])
  const [sortError, setSortError] = useState('')
  const [sortLoading, setSortLoading] = useState(false)

  const [linearQuery, setLinearQuery] = useState('')
  const [linearResults, setLinearResults] = useState(null)
  const [linearError, setLinearError] = useState('')
  const [linearLoading, setLinearLoading] = useState(false)

  const [taskId, setTaskId] = useState('')
  const [idResult, setIdResult] = useState(null)
  const [idError, setIdError] = useState('')
  const [idLoading, setIdLoading] = useState(false)

  const initialFilters = { status: '', minPriority: '', maxPriority: '', deadlineFrom: '', deadlineTo: '', tag: '' }
  const [filters, setFilters] = useState(initialFilters)
  const [filteredTasks, setFilteredTasks] = useState(null)
  const [filterError, setFilterError] = useState('')
  const [filterLoading, setFilterLoading] = useState(false)

  const [topN, setTopN] = useState('10')
  const [topMethod, setTopMethod] = useState('sort')
  const [topTasks, setTopTasks] = useState(null)
  const [topError, setTopError] = useState('')
  const [topLoading, setTopLoading] = useState(false)
  const [exportError, setExportError] = useState('')

  const runSort = async (event) => {
    event.preventDefault()
    setSortLoading(true)
    setSortError('')
    try {
      const tasks = await requestJson(withQuery('/tasks/sorted', sort))
      setSortedTasks(tasks)
    } catch (error) {
      setSortError(error.message)
    } finally {
      setSortLoading(false)
    }
  }

  const runLinearSearch = async (event) => {
    event.preventDefault()
    if (!linearQuery.trim()) {
      setLinearError('Введите часть названия задачи.')
      setLinearResults(null)
      return
    }
    setLinearLoading(true)
    setLinearError('')
    try {
      setLinearResults(await requestJson(withQuery('/tasks/search', { q: linearQuery.trim() })))
    } catch (error) {
      setLinearError(error.message)
      setLinearResults(null)
    } finally {
      setLinearLoading(false)
    }
  }

  const runBinarySearch = async (event) => {
    event.preventDefault()
    if (!taskId || Number(taskId) < 1) {
      setIdError('Введите положительный ID задачи.')
      setIdResult(null)
      return
    }
    setIdLoading(true)
    setIdError('')
    try {
      setIdResult(await requestJson(withQuery('/tasks/by-id', { id: Number(taskId) })))
    } catch (error) {
      setIdError(error.message)
      setIdResult(null)
    } finally {
      setIdLoading(false)
    }
  }

  const runFilter = async (event) => {
    event.preventDefault()
    setFilterLoading(true)
    setFilterError('')
    try {
      setFilteredTasks(await requestJson(withQuery('/tasks/filter', filters)))
    } catch (error) {
      setFilterError(error.message)
      setFilteredTasks(null)
    } finally {
      setFilterLoading(false)
    }
  }

  const resetFilters = async () => {
    setFilters(initialFilters)
    setFilterError('')
    setFilterLoading(true)
    try {
      setFilteredTasks(await requestJson('/tasks/filter'))
    } catch (error) {
      setFilterError(error.message)
      setFilteredTasks(null)
    } finally {
      setFilterLoading(false)
    }
  }

  const runTopN = async (event) => {
    event.preventDefault()
    const count = Number(topN)
    if (!Number.isInteger(count) || count < 1) {
      setTopError('N должно быть целым числом не меньше 1.')
      setTopTasks(null)
      return
    }
    setTopLoading(true)
    setTopError('')
    try {
      setTopTasks(await requestJson(withQuery('/tasks/top-n', { n: count, method: topMethod })))
    } catch (error) {
      setTopError(error.message)
      setTopTasks(null)
    } finally {
      setTopLoading(false)
    }
  }

  const exportTasks = async (format) => {
    setExportError('')
    try {
      const response = await fetch(withQuery(API_BASE + '/tasks/export', { format }))
      if (!response.ok) throw new Error(await getApiError(response, 'Ошибка экспорта'))
      const blob = await response.blob()
      const url = URL.createObjectURL(blob)
      const link = document.createElement('a')
      link.href = url
      link.download = 'tasks.' + format
      document.body.appendChild(link)
      link.click()
      link.remove()
      URL.revokeObjectURL(url)
    } catch (error) {
      setExportError(error.message)
    }
  }

  return (
    <div className="page-stack">
      <PageHeading
        eyebrow="Инструменты анализа"
        title="Алгоритмы и поиск"
        description="Проверьте сортировки и поисковые алгоритмы на текущем списке задач."
        action={
          <div className="export-actions">
            <button type="button" className="btn btn-secondary" onClick={() => exportTasks('csv')}>Экспорт CSV</button>
            <button type="button" className="btn btn-secondary" onClick={() => exportTasks('json')}>Экспорт JSON</button>
          </div>
        }
      />
      {exportError && <div className="api-error" role="alert"><strong>Не удалось экспортировать</strong><span>{exportError}</span></div>}

      <Panel title="Сортировка задач" description="Выберите алгоритм, поле и направление сортировки.">
        <form className="control-grid" onSubmit={runSort}>
          <label className="field">
            <span>Алгоритм</span>
            <select className="form-select" value={sort.method} onChange={event => setSort({ ...sort, method: event.target.value })}>
              <option value="quick">Quick Sort</option>
              <option value="merge">Merge Sort</option>
              <option value="insertion">Insertion Sort</option>
            </select>
          </label>
          <label className="field">
            <span>Поле</span>
            <select className="form-select" value={sort.field} onChange={event => setSort({ ...sort, field: event.target.value })}>
              <option value="priority">Приоритет</option>
              <option value="deadline">Дедлайн</option>
              <option value="name">Название</option>
            </select>
          </label>
          <label className="field">
            <span>Направление</span>
            <select className="form-select" value={sort.direction} onChange={event => setSort({ ...sort, direction: event.target.value })}>
              <option value="asc">По возрастанию</option>
              <option value="desc">По убыванию</option>
            </select>
          </label>
          <button type="submit" className="btn btn-primary" disabled={sortLoading}>
            {sortLoading ? 'Сортировка…' : 'Применить'}
          </button>
        </form>
        <ResultPanel title="Отсортированный список" count={sortedTasks.length} error={sortError}>
          <TaskTable tasks={sortedTasks} />
        </ResultPanel>
      </Panel>

      <div className="two-column-grid">
        <Panel title="Линейный поиск" description="Найдите задачи по части названия.">
          <form className="inline-form" onSubmit={runLinearSearch}>
            <label className="field grow">
              <span>Название содержит</span>
              <input className="form-input" type="search" value={linearQuery} onChange={event => setLinearQuery(event.target.value)} placeholder="Например, отчёт" />
            </label>
            <button type="submit" className="btn btn-primary" disabled={linearLoading}>{linearLoading ? 'Поиск…' : 'Найти'}</button>
          </form>
          {linearResults && (
            <ResultPanel title="Результаты" count={linearResults.length} error={linearError}>
              <TaskTable tasks={linearResults} emptyText="Совпадений не найдено." />
            </ResultPanel>
          )}
          {!linearResults && linearError && <div className="inline-error" role="alert">{linearError}</div>}
        </Panel>

        <Panel title="Бинарный поиск по ID" description="Поиск конкретной задачи по её идентификатору.">
          <form className="inline-form" onSubmit={runBinarySearch}>
            <label className="field grow">
              <span>ID задачи</span>
              <input className="form-input" type="number" min="1" step="1" required value={taskId} onChange={event => setTaskId(event.target.value)} placeholder="Например, 12" />
            </label>
            <button type="submit" className="btn btn-primary" disabled={idLoading}>{idLoading ? 'Поиск…' : 'Найти'}</button>
          </form>
          {idError && <div className="inline-error" role="alert">{idError}</div>}
          {idResult && (
            <ResultPanel title="Найдена задача">
              <TaskTable tasks={[idResult]} />
            </ResultPanel>
          )}
        </Panel>
      </div>

      <Panel title="Комбинационные фильтры" description="Условия применяются одновременно.">
        <form className="filter-grid" onSubmit={runFilter}>
          <label className="field">
            <span>Статус</span>
            <select className="form-select" value={filters.status} onChange={event => setFilters({ ...filters, status: event.target.value })}>
              <option value="">Любой статус</option>
              <option value="false">Активные</option>
              <option value="true">Выполненные</option>
            </select>
          </label>
          <label className="field">
            <span>Приоритет от</span>
            <input className="form-input" type="number" min="1" max="10" value={filters.minPriority} onChange={event => setFilters({ ...filters, minPriority: event.target.value })} />
          </label>
          <label className="field">
            <span>Приоритет до</span>
            <input className="form-input" type="number" min="1" max="10" value={filters.maxPriority} onChange={event => setFilters({ ...filters, maxPriority: event.target.value })} />
          </label>
          <label className="field">
            <span>Дедлайн с</span>
            <input className="form-input" type="date" value={filters.deadlineFrom} onChange={event => setFilters({ ...filters, deadlineFrom: event.target.value })} />
          </label>
          <label className="field">
            <span>Дедлайн по</span>
            <input className="form-input" type="date" value={filters.deadlineTo} onChange={event => setFilters({ ...filters, deadlineTo: event.target.value })} />
          </label>
          <label className="field">
            <span>Тег</span>
            <input className="form-input" type="text" value={filters.tag} onChange={event => setFilters({ ...filters, tag: event.target.value })} placeholder="Например, backend" />
          </label>
          <div className="form-actions">
            <button type="button" className="btn btn-secondary" onClick={resetFilters} disabled={filterLoading}>Сбросить</button>
            <button type="submit" className="btn btn-primary" disabled={filterLoading}>{filterLoading ? 'Фильтрация…' : 'Применить фильтры'}</button>
          </div>
        </form>
        {filteredTasks && (
          <ResultPanel title="Отфильтрованные задачи" count={filteredTasks.length} error={filterError}>
            <TaskTable tasks={filteredTasks} emptyText="Задачи по этим условиям не найдены." />
          </ResultPanel>
        )}
        {!filteredTasks && filterError && <div className="inline-error" role="alert">{filterError}</div>}
      </Panel>

      <Panel title="Top-N приоритетных задач" description="Сравните выбор N задач полной сортировкой и двоичным деревом поиска.">
        <form className="control-grid topn-controls" onSubmit={runTopN}>
          <label className="field">
            <span>Количество N</span>
            <input className="form-input" type="number" min="1" step="1" required value={topN} onChange={event => setTopN(event.target.value)} />
          </label>
          <label className="field">
            <span>Метод</span>
            <select className="form-select" value={topMethod} onChange={event => setTopMethod(event.target.value)}>
              <option value="sort">Sort</option>
              <option value="bst">BST</option>
            </select>
          </label>
          <button type="submit" className="btn btn-primary" disabled={topLoading}>{topLoading ? 'Расчёт…' : 'Показать Top-N'}</button>
        </form>
        {topError && <div className="inline-error" role="alert">{topError}</div>}
        {topTasks && (
          <ResultPanel title={'Топ-' + topN + ' по приоритету'} count={topTasks.length}>
            <TaskTable tasks={topTasks} numbered />
          </ResultPanel>
        )}
      </Panel>
    </div>
  )
}

function buildGraphLayout(tasks, edges) {
  const nodeWidth = 212
  const nodeHeight = 76
  const gapX = 88
  const gapY = 26
  const padding = 28
  const ids = tasks.map(task => task.id)
  const validIds = new Set(ids)
  const outgoing = new Map(ids.map(id => [id, []]))
  const indegree = new Map(ids.map(id => [id, 0]))
  const layers = new Map(ids.map(id => [id, 0]))
  const validEdges = edges.filter(edge => validIds.has(edge.taskId) && validIds.has(edge.dependsOnId))

  validEdges.forEach(edge => {
    outgoing.get(edge.dependsOnId).push(edge.taskId)
    indegree.set(edge.taskId, indegree.get(edge.taskId) + 1)
  })

  const queue = ids.filter(id => indegree.get(id) === 0).sort((a, b) => a - b)
  while (queue.length) {
    const current = queue.shift()
    outgoing.get(current).forEach(next => {
      layers.set(next, Math.max(layers.get(next), layers.get(current) + 1))
      indegree.set(next, indegree.get(next) - 1)
      if (indegree.get(next) === 0) {
        queue.push(next)
        queue.sort((a, b) => a - b)
      }
    })
  }

  const groups = new Map()
  ids.forEach(id => {
    const layer = layers.get(id) || 0
    if (!groups.has(layer)) groups.set(layer, [])
    groups.get(layer).push(id)
  })
  groups.forEach(group => group.sort((a, b) => a - b))

  const positions = new Map()
  Array.from(groups.keys()).sort((a, b) => a - b).forEach(layer => {
    groups.get(layer).forEach((id, index) => {
      positions.set(id, {
        x: padding + layer * (nodeWidth + gapX),
        y: padding + index * (nodeHeight + gapY),
      })
    })
  })

  const maxRows = Math.max(1, ...Array.from(groups.values()).map(group => group.length))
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

function DependencyGraph({ tasks, edges }) {
  const layout = useMemo(() => buildGraphLayout(tasks, edges), [tasks, edges])
  const tasksById = useMemo(() => new Map(tasks.map(task => [task.id, task])), [tasks])

  if (tasks.length === 0) {
    return <div className="empty-results">Сначала добавьте задачи, чтобы построить граф.</div>
  }

  return (
    <div className="graph-viewport">
      <svg
        width={layout.width}
        height={layout.height}
        viewBox={'0 0 ' + layout.width + ' ' + layout.height}
        role="img"
        aria-label="Граф зависимостей задач. Стрелка ведёт от обязательной задачи к задаче, которая от неё зависит."
      >
        <defs>
          <marker id="dependency-arrow" markerWidth="10" markerHeight="10" refX="8" refY="5" orient="auto" markerUnits="strokeWidth">
            <path d="M 0 0 L 10 5 L 0 10 z" className="graph-arrow" />
          </marker>
        </defs>
        {layout.edges.map((edge, index) => {
          const source = layout.positions.get(edge.dependsOnId)
          const target = layout.positions.get(edge.taskId)
          const startX = source.x + layout.nodeWidth
          const startY = source.y + layout.nodeHeight / 2
          const endX = target.x
          const endY = target.y + layout.nodeHeight / 2
          const curve = Math.max(32, (endX - startX) / 2)
          const sourceTask = tasksById.get(edge.dependsOnId)
          const targetTask = tasksById.get(edge.taskId)
          return (
            <path
              key={index}
              d={'M ' + startX + ' ' + startY + ' C ' + (startX + curve) + ' ' + startY + ', ' + (endX - curve) + ' ' + endY + ', ' + endX + ' ' + endY}
              className="graph-edge"
              markerEnd="url(#dependency-arrow)"
            >
              <title>{sourceTask.name + ' → ' + targetTask.name}</title>
            </path>
          )
        })}
        {tasks.map(task => {
          const position = layout.positions.get(task.id)
          return (
            <g key={task.id} transform={'translate(' + position.x + ' ' + position.y + ')'}>
              <title>Задача {task.id}: {task.name}</title>
              <rect width={layout.nodeWidth} height={layout.nodeHeight} rx="12" className="graph-node" />
              <text x="16" y="27" className="graph-node-id">ЗАДАЧА {task.id} · ПРИОРИТЕТ {task.priority}</text>
              <text x="16" y="52" className="graph-node-name">
                {task.name.length > 23 ? task.name.slice(0, 22) + '…' : task.name}
              </text>
            </g>
          )
        })}
      </svg>
    </div>
  )
}

export function DependenciesPage() {
  const [tasks, setTasks] = useState([])
  const [edges, setEdges] = useState([])
  const [taskId, setTaskId] = useState('')
  const [dependsOnId, setDependsOnId] = useState('')
  const [edgeToRemove, setEdgeToRemove] = useState('')
  const [loading, setLoading] = useState(true)
  const [submitting, setSubmitting] = useState(false)
  const [error, setError] = useState('')
  const [notice, setNotice] = useState('')

  const loadGraph = useCallback(async () => {
    setLoading(true)
    try {
      const [nextTasks, nextEdges] = await Promise.all([
        requestJson('/tasks'),
        requestJson('/dependencies'),
      ])
      setTasks(nextTasks)
      setEdges(nextEdges)
      setTaskId(current => current || (nextTasks[0] ? String(nextTasks[0].id) : ''))
      setDependsOnId(current => current || (nextTasks[1] ? String(nextTasks[1].id) : ''))
      setEdgeToRemove(current => nextEdges.some(edge => current === edge.taskId + ':' + edge.dependsOnId)
        ? current
        : (nextEdges[0] ? nextEdges[0].taskId + ':' + nextEdges[0].dependsOnId : ''))
      setError('')
    } catch (loadError) {
      setError(loadError.message)
    } finally {
      setLoading(false)
    }
  }, [])

  useEffect(() => {
    let active = true
    Promise.all([
      requestJson('/tasks'),
      requestJson('/dependencies'),
    ])
      .then(([nextTasks, nextEdges]) => {
        if (!active) return
        setTasks(nextTasks)
        setEdges(nextEdges)
        setTaskId(current => current || (nextTasks[0] ? String(nextTasks[0].id) : ''))
        setDependsOnId(current => current || (nextTasks[1] ? String(nextTasks[1].id) : ''))
        setEdgeToRemove(current => nextEdges.some(edge => current === edge.taskId + ':' + edge.dependsOnId)
          ? current
          : (nextEdges[0] ? nextEdges[0].taskId + ':' + nextEdges[0].dependsOnId : ''))
      })
      .catch(loadError => { if (active) setError(loadError.message) })
      .finally(() => { if (active) setLoading(false) })
    return () => { active = false }
  }, [])

  const addDependency = async (event) => {
    event.preventDefault()
    setError('')
    setNotice('')
    if (!taskId || !dependsOnId || taskId === dependsOnId) {
      setError('Выберите две разные задачи для связи.')
      return
    }
    setSubmitting(true)
    try {
      await requestJson('/dependencies', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ taskId: Number(taskId), dependsOnId: Number(dependsOnId) }),
      })
      setNotice('Зависимость добавлена.')
      await loadGraph()
    } catch (requestError) {
      setError(requestError.message)
    } finally {
      setSubmitting(false)
    }
  }

  const removeDependency = async (event) => {
    event.preventDefault()
    setError('')
    setNotice('')
    if (!edgeToRemove) return
    const [dependentId, prerequisiteId] = edgeToRemove.split(':').map(Number)
    setSubmitting(true)
    try {
      await requestJson(withQuery('/dependencies', { taskId: dependentId, dependsOnId: prerequisiteId }), { method: 'DELETE' })
      setNotice('Зависимость удалена.')
      await loadGraph()
    } catch (requestError) {
      setError(requestError.message)
    } finally {
      setSubmitting(false)
    }
  }

  const taskNames = useMemo(() => new Map(tasks.map(task => [task.id, task.name])), [tasks])

  return (
    <div className="page-stack">
      <PageHeading
        eyebrow="Планирование выполнения"
        title="Зависимости задач"
        description="Связывайте задачи, проверяйте циклы и смотрите порядок выполнения."
      />
      {error && (
        <div className="api-error" role="alert" aria-live="assertive">
          <strong>Ошибка сервера</strong>
          <span>{error}</span>
        </div>
      )}
      {notice && <div className="api-success" role="status">{notice}</div>}

      <div className="two-column-grid dependency-forms">
        <Panel title="Добавить связь" description="Задача A зависит от задачи B. Стрелка на схеме будет идти B → A.">
          <form className="dependency-form" onSubmit={addDependency}>
            <label className="field">
              <span>Задача A</span>
              <select className="form-select" value={taskId} onChange={event => setTaskId(event.target.value)} required disabled={tasks.length === 0}>
                <option value="" disabled>Выберите задачу</option>
                {tasks.map(task => <option key={task.id} value={task.id}>{task.id} · {task.name}</option>)}
              </select>
            </label>
            <label className="field">
              <span>Зависит от задачи B</span>
              <select className="form-select" value={dependsOnId} onChange={event => setDependsOnId(event.target.value)} required disabled={tasks.length < 2}>
                <option value="" disabled>Выберите обязательную задачу</option>
                {tasks.map(task => <option key={task.id} value={task.id} disabled={String(task.id) === taskId}>{task.id} · {task.name}</option>)}
              </select>
            </label>
            <button className="btn btn-primary" type="submit" disabled={submitting || tasks.length < 2}>
              {submitting ? 'Сохранение…' : 'Добавить зависимость'}
            </button>
            {tasks.length < 2 && <p className="form-help">Для связи нужны как минимум две задачи.</p>}
          </form>
        </Panel>

        <Panel title="Удалить связь" description="Выберите существующую зависимость A зависит от B.">
          <form className="dependency-form" onSubmit={removeDependency}>
            <label className="field">
              <span>Связь</span>
              <select className="form-select" value={edgeToRemove} onChange={event => setEdgeToRemove(event.target.value)} required disabled={edges.length === 0}>
                <option value="" disabled>Нет связей для удаления</option>
                {edges.map(edge => (
                  <option key={edge.taskId + ':' + edge.dependsOnId} value={edge.taskId + ':' + edge.dependsOnId}>
                    {edge.taskId} · {taskNames.get(edge.taskId) || 'Задача'} зависит от {edge.dependsOnId} · {taskNames.get(edge.dependsOnId) || 'Задача'}
                  </option>
                ))}
              </select>
            </label>
            <button className="btn btn-danger" type="submit" disabled={submitting || edges.length === 0}>
              Удалить выбранную связь
            </button>
            {edges.length === 0 && <p className="form-help">Связей пока нет.</p>}
          </form>
        </Panel>
      </div>

      <Panel title="Граф зависимостей" description="Стрелка ведёт от обязательной задачи к той, которую она блокирует.">
        {loading
          ? <div className="loading"><div className="spinner" />Загрузка графа…</div>
          : <DependencyGraph tasks={tasks} edges={edges} />}
        {edges.length > 0 && (
          <div className="dependency-list">
            <h4>Связи</h4>
            <ul>
              {edges.map(edge => (
                <li key={edge.taskId + ':' + edge.dependsOnId}>
                  <span>{taskNames.get(edge.dependsOnId) || ('Задача ' + edge.dependsOnId)} <span aria-hidden="true">→</span> {taskNames.get(edge.taskId) || ('Задача ' + edge.taskId)}</span>
                  <span className="text-brand-fg-subtle">{edge.dependsOnId} → {edge.taskId}</span>
                </li>
              ))}
            </ul>
          </div>
        )}
      </Panel>
    </div>
  )
}

const benchmarkMetrics = [
  { path: ['sorting', 'quickSort'], label: 'Quick Sort', tone: 'quick' },
  { path: ['sorting', 'mergeSort'], label: 'Merge Sort', tone: 'merge' },
  { path: ['sorting', 'insertionSort'], label: 'Insertion Sort', tone: 'insertion' },
  { path: ['searching', 'linearSearch'], label: 'Линейный поиск', tone: 'insertion' },
  { path: ['searching', 'binarySearch'], label: 'Бинарный поиск', tone: 'quick' },
  { path: ['topN', 'bySort'], label: 'Top-N · Sort', tone: 'quick' },
  { path: ['topN', 'byBST'], label: 'Top-N · BST', tone: 'merge' },
]

const sortingSeries = benchmarkMetrics.slice(0, 3)
const searchingSeries = benchmarkMetrics.slice(3, 5)
const topNSeries = benchmarkMetrics.slice(5, 7)

function getNestedValue(object, path) {
  return path.reduce((value, key) => value?.[key], object)
}

function formatBenchmark(value) {
  return value == null ? '—' : Number(value).toLocaleString(undefined, { maximumFractionDigits: 3 })
}

function BenchmarkBarChart({ title, description, rows, series, unit }) {
  return (
    <Panel title={title} description={description}>
      <div className="chart-legend" aria-label={'Легенда: ' + title}>
        {series.map(metric => (
          <span key={metric.path.join('.')}><i className={'legend-dot ' + metric.tone} />{metric.label}</span>
        ))}
      </div>
      <div className="benchmark-chart">
        {rows.map(row => {
          const rowValues = series
            .map(metric => getNestedValue(row, metric.path))
            .filter(value => Number.isFinite(value))
          const rowMax = Math.max(0.001, ...rowValues)
          return (
            <div className="chart-row" key={row.size}>
              <span className="chart-size">{Number(row.size).toLocaleString()}</span>
              <div className="chart-bars">
                {series.map(metric => {
                  const value = getNestedValue(row, metric.path)
                  const width = value == null ? 0 : Math.max(2, (value / rowMax) * 100)
                  return (
                    <div className="chart-series" key={metric.path.join('.')}>
                      <span className="chart-series-label">{metric.label}</span>
                      {value == null
                        ? <span className="chart-skipped">Не запускался</span>
                        : (
                          <div className="chart-track">
                            <div
                              className={'chart-bar ' + metric.tone}
                              style={{ width: width + '%' }}
                              title={metric.label + ': ' + formatBenchmark(value) + ' ' + unit}
                            />
                          </div>
                        )}
                      {value != null && <span className="chart-value">{formatBenchmark(value)} {unit}</span>}
                    </div>
                  )
                })}
              </div>
            </div>
          )
        })}
      </div>
    </Panel>
  )
}

export function BenchmarkReportPage() {
  const [data, setData] = useState(null)
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState('')

  useEffect(() => {
    let active = true
    requestJson('/benchmarks')
      .then(result => { if (active) setData(result) })
      .catch(requestError => { if (active) setError(requestError.message) })
      .finally(() => { if (active) setLoading(false) })
    return () => { active = false }
  }, [])

  const rows = data?.results || []
  const unit = data?.meta?.unit || 'us'

  if (loading) return <div className="loading"><div className="spinner" />Запуск бенчмарков…</div>
  if (error) return <div className="api-error" role="alert"><strong>Не удалось загрузить бенчмарки</strong><span>{error}</span></div>
  if (rows.length === 0) return <div className="empty-results">Сервер не вернул результаты бенчмарков.</div>

  return (
    <div className="page-stack">
      <PageHeading
        eyebrow="Производительность"
        title="Бенчмарки алгоритмов"
        description="Замеры используют детерминированный набор задач. Все значения показаны в микросекундах."
      />
      <div className="benchmark-meta">
        <div><span>Единицы</span><strong>{unit}</strong></div>
        <div><span>Top-N</span><strong>{data.meta?.topN ?? '—'}</strong></div>
        <div><span>Seed</span><strong>{data.meta?.seed ?? '—'}</strong></div>
        <div><span>Поле сортировки</span><strong>{data.meta?.sortField || '—'}</strong></div>
        <div><span>Размеров выборки</span><strong>{rows.length}</strong></div>
      </div>

      <Panel title="Результаты замеров" description="Insertion Sort пропускается на больших выборках из-за квадратичной сложности.">
        <div className="table-container benchmark-table">
          <table>
            <thead>
              <tr>
                <th rowSpan="2">Задач</th>
                <th colSpan="3">Сортировка</th>
                <th colSpan="2">Поиск</th>
                <th colSpan="2">Top-N</th>
              </tr>
              <tr>
                {benchmarkMetrics.map(metric => <th key={metric.path.join('.')}>{metric.label}</th>)}
              </tr>
            </thead>
            <tbody>
              {rows.map(row => (
                <tr key={row.size}>
                  <td className="font-bold tabular-nums text-accent">{Number(row.size).toLocaleString()}</td>
                  {benchmarkMetrics.map(metric => (
                    <td key={metric.path.join('.')} className="tabular-nums font-mono">
                      {formatBenchmark(getNestedValue(row, metric.path))}
                    </td>
                  ))}
                </tr>
              ))}
            </tbody>
          </table>
        </div>
        <p className="table-note">— означает, что алгоритм не запускался для этого размера.</p>
      </Panel>

      <BenchmarkBarChart
        title="Время сортировки (Quick vs Merge vs Insertion)"
        description="Масштаб нормирован отдельно для каждого размера выборки, чтобы было удобно сравнивать алгоритмы внутри одной строки."
        rows={rows}
        series={sortingSeries}
        unit={unit}
      />

      <BenchmarkBarChart
        title="Время поиска (Линейный vs Бинарный)"
        description="Сравнение линейного поиска по подстроке O(n) и бинарного поиска по ID O(log n) на одном размере выборки."
        rows={rows}
        series={searchingSeries}
        unit={unit}
      />

      <BenchmarkBarChart
        title="Выборка Top-N (Полная сортировка vs BST)"
        description="Сравнение получения N приоритетных задач через Quick Sort и через двоичное дерево поиска (BST)."
        rows={rows}
        series={topNSeries}
        unit={unit}
      />

      {data.complexity && (
        <Panel title="Оценка сложности" description="Асимптотическая сложность алгоритмов из отчёта.">
          <div className="complexity-grid">
            {Object.entries(data.complexity).map(([name, value]) => (
              <div className="complexity-item" key={name}>
                <strong>{name}</strong>
                <code>{value}</code>
              </div>
            ))}
          </div>
        </Panel>
      )}
    </div>
  )
}