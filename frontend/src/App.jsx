import { useState, useEffect, useCallback } from 'react'
import './index.css'

const API_BASE = '/api'

function App() {
  const [activePage, setActivePage] = useState('tasks')
  const [toasts, setToasts] = useState([])

  const showToast = useCallback((message, type = 'info') => {
    const id = Date.now()
    setToasts(prev => [...prev, { id, message, type }])
    setTimeout(() => setToasts(prev => prev.filter(t => t.id !== id)), 4000)
  }, [])

  return (
    <div className="min-h-screen flex flex-col">
      <header className="bg-brand-bg-elevated border-b border-brand-border px-8 h-[64px] flex items-center justify-between sticky top-0 z-[100] shadow-card">
        <h1 className="text-xl font-semibold text-brand-fg tracking-tight">Task Manager</h1>
        <nav className="flex gap-2">
          <button
            className={`btn ${activePage === 'tasks' ? 'btn-primary' : 'btn-secondary'}`}
            onClick={() => setActivePage('tasks')}
          >
            Задачи
          </button>
          <button
            className={`btn ${activePage === 'stats' ? 'btn-primary' : 'btn-secondary'}`}
            onClick={() => setActivePage('stats')}
          >
            Статистика
          </button>
          <button
            className={`btn ${activePage === 'recommended' ? 'btn-primary' : 'btn-secondary'}`}
            onClick={() => setActivePage('recommended')}
          >
            Рекомендации
          </button>
          <button
            className={`btn ${activePage === 'benchmarks' ? 'btn-primary' : 'btn-secondary'}`}
            onClick={() => setActivePage('benchmarks')}
          >
            Бенчмарки
          </button>
        </nav>
      </header>

      <main className="flex-1 px-8 py-8 max-w-[1400px] w-full mx-auto flex flex-col gap-6">
        {activePage === 'tasks' && <TasksPage showToast={showToast} />}
        {activePage === 'stats' && <StatsPage />}
        {activePage === 'recommended' && <RecommendedPage />}
        {activePage === 'benchmarks' && <BenchmarksPage />}
      </main>

      <div className="toast-container">
        {toasts.map(toast => (
          <div key={toast.id} className={`toast ${toast.type}`}>
            <span>{toast.message}</span>
          </div>
        ))}
      </div>
    </div>
  )
}

// ==================== Tasks Page ====================
function TasksPage({ showToast }) {
  const [tasks, setTasks] = useState([])
  const [loading, setLoading] = useState(true)
  const [modalOpen, setModalOpen] = useState(false)
  const [editingTask, setEditingTask] = useState(null)
  const [formData, setFormData] = useState({
    name: '',
    priority: 5,
    deadline: '',
    status: false,
    tags: ''
  })
  const [submitting, setSubmitting] = useState(false)

  const fetchTasks = useCallback(async () => {
    try {
      const res = await fetch(`${API_BASE}/tasks`)
      if (!res.ok) throw new Error('Failed to fetch tasks')
      const data = await res.json()
      setTasks(data)
    } catch (err) {
      showToast('Ошибка загрузки задач', 'error')
    } finally {
      setLoading(false)
    }
  }, [showToast])

  useEffect(() => { fetchTasks() }, [fetchTasks])

  const openCreateModal = () => {
    setEditingTask(null)
    setFormData({ name: '', priority: 5, deadline: '', status: false, tags: '' })
    setModalOpen(true)
  }

  const openEditModal = (task) => {
    setEditingTask(task)
    setFormData({
      name: task.name,
      priority: task.priority,
      deadline: task.deadline,
      status: task.status,
      tags: task.tags.join(', ')
    })
    setModalOpen(true)
  }

  const handleSubmit = async (e) => {
    e.preventDefault()
    setSubmitting(true)
    try {
      const payload = {
        name: formData.name.trim(),
        priority: parseInt(formData.priority),
        deadline: formData.deadline,
        status: formData.status,
        tags: formData.tags.split(',').map(t => t.trim()).filter(Boolean)
      }
      const url = editingTask
        ? `${API_BASE}/tasks/${editingTask.id}`
        : `${API_BASE}/tasks`
      const method = editingTask ? 'PUT' : 'POST'
      const res = await fetch(url, {
        method,
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(payload)
      })
      if (!res.ok) {
        const err = await res.json()
        throw new Error(err.error || 'Ошибка сохранения')
      }
      showToast(editingTask ? 'Задача обновлена' : 'Задача создана', 'success')
      setModalOpen(false)
      fetchTasks()
    } catch (err) {
      showToast(err.message, 'error')
    } finally {
      setSubmitting(false)
    }
  }

  const handleDelete = async (id) => {
    if (!window.confirm('Удалить задачу?')) return
    try {
      const res = await fetch(`${API_BASE}/tasks/${id}`, { method: 'DELETE' })
      if (!res.ok) throw new Error('Ошибка удаления')
      showToast('Задача удалена', 'success')
      fetchTasks()
    } catch (err) {
      showToast(err.message, 'error')
    }
  }

  const handleToggleStatus = async (task) => {
    try {
      const res = await fetch(`${API_BASE}/tasks/${task.id}`, {
        method: 'PUT',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ ...task, status: !task.status })
      })
      if (!res.ok) throw new Error('Ошибка обновления')
      fetchTasks()
    } catch (err) {
      showToast(err.message, 'error')
    }
  }

  const handleImport = async (e) => {
    const file = e.target.files[0]
    if (!file) return
    const text = await file.text()
    const isJson = file.name.endsWith('.json')
    try {
      const res = await fetch(`${API_BASE}/tasks/import`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ format: isJson ? 'json' : 'csv', content: text })
      })
      if (!res.ok) throw new Error('Ошибка импорта')
      showToast(`${isJson ? 'JSON' : 'CSV'} импортирован`, 'success')
      fetchTasks()
    } catch (err) {
      showToast(err.message, 'error')
    }
    e.target.value = ''
  }

  if (loading) return <div className="loading"><div className="spinner"></div>Загрузка...</div>

  return (
    <div className="flex flex-col gap-6">
      <div className="page-header flex items-center justify-between flex-wrap gap-4">
        <div>
          <h2 className="text-2xl font-semibold text-brand-fg tracking-tight">Задачи</h2>
          <p className="text-brand-fg-muted">Управление списком задач</p>
        </div>
        <div className="flex gap-3 flex-wrap items-center">
          <input
            type="file"
            accept=".json,.csv"
            onChange={handleImport}
            className="hidden"
            id="import-file"
            ref={el => el && (window.importFileRef = el)}
          />
          <button className="btn btn-secondary" onClick={() => window.importFileRef?.click()}>
            Импорт
          </button>
          <button className="btn btn-primary" onClick={openCreateModal}>
            + Добавить задачу
          </button>
        </div>
      </div>

      {tasks.length === 0 ? (
        <div className="card">
          <div className="empty-state">
            <svg className="empty-state-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.5">
              <path d="M9 5H7a2 2 0 00-2 2v12a2 2 0 002 2h10a2 2 0 002-2V7a2 2 0 00-2-2h-2M9 5a2 2 0 002 2h2a2 2 0 002-2M9 5a2 2 0 012-2h2a2 2 0 012 2" />
            </svg>
            <p className="empty-state-title">Нет задач</p>
            <p className="empty-state-text">Создайте первую задачу или импортируйте из файла</p>
          </div>
        </div>
      ) : (
        <div className="card overflow-x-auto">
          <table>
            <thead>
              <tr>
                <th>ID</th>
                <th>Название</th>
                <th>Приоритет</th>
                <th>Дедлайн</th>
                <th>Статус</th>
                <th>Теги</th>
                <th className="w-[120px]">Действия</th>
              </tr>
            </thead>
            <tbody>
              {tasks.map(task => (
                <tr key={task.id}>
                  <td className="tabular-nums text-brand-fg-muted">{task.id}</td>
                  <td className="font-medium">{task.name}</td>
                  <td>
                    <span className="badge badge-priority">{task.priority}</span>
                  </td>
                  <td className="text-brand-fg-muted">{task.deadline || '—'}</td>
                  <td>
                    <span className={`badge ${task.status ? 'badge-status-completed' : 'badge-status-pending'}`}>
                      {task.status ? 'Выполнено' : 'Активно'}
                    </span>
                  </td>
                  <td>
                    <div className="flex flex-wrap gap-1">
                      {task.tags.map(tag => (
                        <span key={tag} className="badge badge-tag">{tag}</span>
                      ))}
                    </div>
                  </td>
                  <td>
                    <div className="flex gap-1">
                      <button
                        className="btn btn-ghost"
                        onClick={() => handleToggleStatus(task)}
                        title={task.status ? 'Отметить активной' : 'Отметить выполненной'}
                      >
                        {task.status ? '↩' : '✓'}
                      </button>
                      <button className="btn btn-ghost" onClick={() => openEditModal(task)} title="Редактировать">
                        ✎
                      </button>
                      <button className="btn btn-ghost btn-danger" onClick={() => handleDelete(task.id)} title="Удалить">
                        🗑
                      </button>
                    </div>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}

      {modalOpen && (
        <div className="modal-overlay" onClick={() => setModalOpen(false)}>
          <div className="modal" onClick={e => e.stopPropagation()}>
            <div className="modal-header">
              <h3 className="modal-title">{editingTask ? 'Редактировать задачу' : 'Новая задача'}</h3>
              <button className="modal-close" onClick={() => setModalOpen(false)}>✕</button>
            </div>
            <form onSubmit={handleSubmit} className="modal-body space-y-5">
              <div>
                <label className="form-label">Название *</label>
                <input
                  type="text"
                  className="form-input mt-1.5 w-full"
                  value={formData.name}
                  onChange={e => setFormData(prev => ({ ...prev, name: e.target.value }))}
                  required
                  placeholder="Название задачи"
                  autoFocus
                />
              </div>
              <div className="grid gap-4 sm:grid-cols-2">
                <div>
                  <label className="form-label">Приоритет (1-10)</label>
                  <select className="form-select mt-1.5 w-full" value={formData.priority} onChange={e => setFormData(prev => ({ ...prev, priority: parseInt(e.target.value) }))}>
                    {[10,9,8,7,6,5,4,3,2,1].map(p => <option key={p} value={p}>{p}</option>)}
                  </select>
                </div>
                <div>
                  <label className="form-label">Дедлайн</label>
                  <input
                    type="date"
                    className="form-input mt-1.5 w-full"
                    value={formData.deadline}
                    onChange={e => setFormData(prev => ({ ...prev, deadline: e.target.value }))}
                  />
                </div>
              </div>
              <div>
                <label className="form-label">Теги (через запятую)</label>
                <input
                  type="text"
                  className="form-input mt-1.5 w-full"
                  value={formData.tags}
                  onChange={e => setFormData(prev => ({ ...prev, tags: e.target.value }))}
                  placeholder="backend, urgent, api"
                />
              </div>
              <div>
                <label className="flex items-center gap-2 cursor-pointer">
                  <input
                    type="checkbox"
                    checked={formData.status}
                    onChange={e => setFormData(prev => ({ ...prev, status: e.target.checked }))}
                    className="w-4.5 h-4.5 accent-accent"
                  />
                  <span className="form-label mb-0">Выполнено</span>
                </label>
              </div>
              <div className="modal-footer">
                <button type="button" className="btn btn-secondary" onClick={() => setModalOpen(false)}>
                  Отмена
                </button>
                <button type="submit" className="btn btn-primary" disabled={submitting}>
                  {submitting ? 'Сохранение...' : (editingTask ? 'Сохранить' : 'Создать')}
                </button>
              </div>
            </form>
          </div>
        </div>
      )}
    </div>
  )
}

// ==================== Stats Page ====================
function StatsPage() {
  const [stats, setStats] = useState(null)
  const [loading, setLoading] = useState(true)

  useEffect(() => {
    fetch(`${API_BASE}/stats`)
      .then(res => res.json())
      .then(data => { setStats(data); setLoading(false) })
      .catch(() => setLoading(false))
  }, [])

  if (loading) return <div className="loading"><div className="spinner"></div>Загрузка...</div>
  if (!stats) return <div className="error-message">Не удалось загрузить статистику</div>

  const maxCount = Math.max(...Object.values(stats.byPriority || {}), 1)

  return (
    <div className="flex flex-col gap-6">
      <div className="page-header flex items-center justify-between flex-wrap gap-4">
        <div>
          <h2 className="text-2xl font-semibold text-brand-fg tracking-tight">Статистика</h2>
          <p className="text-brand-fg-muted">Обзор задач и распределение приоритетов</p>
        </div>
      </div>

      <div className="stats-grid">
        <div className="stat-card total">
          <span className="stat-label">Всего задач</span>
          <span className="stat-value">{stats.total}</span>
        </div>
        <div className="stat-card completed">
          <span className="stat-label">Выполнено</span>
          <span className="stat-value">{stats.completed}</span>
        </div>
        <div className="stat-card pending">
          <span className="stat-label">В работе</span>
          <span className="stat-value">{stats.pending}</span>
        </div>
      </div>

      <div className="card">
        <div className="card-header">
          <h3 className="card-title">Распределение по приоритетам</h3>
        </div>
        <div className="card-body">
          <div className="priority-distribution">
            {[10,9,8,7,6,5,4,3,2,1].map(p => {
              const count = stats.byPriority?.[p] || 0
              const width = (count / maxCount) * 100
              return (
                <div key={p} className="priority-bar-row">
                  <span className="priority-label">{p}</span>
                  <div className="priority-bar-track">
                    <div className="priority-bar-fill" style={{ width: `${width}%` }}></div>
                  </div>
                  <span className="priority-count">{count}</span>
                </div>
              )
            })}
          </div>
        </div>
      </div>
    </div>
  )
}

// ==================== Recommended Page ====================
function RecommendedPage() {
  const [tasks, setTasks] = useState([])
  const [loading, setLoading] = useState(true)

  useEffect(() => {
    fetch(`${API_BASE}/tasks/recommended`)
      .then(res => res.json())
      .then(data => { setTasks(data); setLoading(false) })
      .catch(() => setLoading(false))
  }, [])

  if (loading) return <div className="loading"><div className="spinner"></div>Загрузка...</div>

  return (
    <div className="flex flex-col gap-6">
      <div className="page-header flex items-center justify-between flex-wrap gap-4">
        <div>
          <h2 className="text-2xl font-semibold text-brand-fg tracking-tight">Рекомендованный порядок</h2>
          <p className="text-brand-fg-muted">Топологическая сортировка с учётом приоритетов и зависимостей</p>
        </div>
      </div>

      {tasks.length === 0 ? (
        <div className="card">
          <div className="empty-state">
            <svg className="empty-state-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.5">
              <path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z" />
            </svg>
            <p className="empty-state-title">Нет задач</p>
            <p className="empty-state-text">Добавьте задачи, чтобы увидеть рекомендации</p>
          </div>
        </div>
      ) : (
        <div className="card overflow-x-auto">
          <table>
            <thead>
              <tr>
                <th>#</th>
                <th>Название</th>
                <th>Приоритет</th>
                <th>Дедлайн</th>
                <th>Статус</th>
                <th>Теги</th>
              </tr>
            </thead>
            <tbody>
              {tasks.map((task, idx) => (
                <tr key={task.id} style={{ opacity: task.status ? 0.6 : 1 }}>
                  <td className="font-bold text-accent">{idx + 1}</td>
                  <td className="font-medium">{task.name}</td>
                  <td><span className="badge badge-priority">{task.priority}</span></td>
                  <td className="text-brand-fg-muted">{task.deadline || '—'}</td>
                  <td>
                    <span className={`badge ${task.status ? 'badge-status-completed' : 'badge-status-pending'}`}>
                      {task.status ? 'Выполнено' : 'Активно'}
                    </span>
                  </td>
                  <td>
                    <div className="flex flex-wrap gap-1">
                      {task.tags.map(tag => (
                        <span key={tag} className="badge badge-tag">{tag}</span>
                      ))}
                    </div>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </div>
  )
}

// ==================== Benchmarks Page ====================
function BenchmarksPage() {
  const [data, setData] = useState(null)
  const [loading, setLoading] = useState(true)

  useEffect(() => {
    fetch(`${API_BASE}/benchmarks`)
      .then(res => res.json())
      .then(data => { setData(data); setLoading(false) })
      .catch(() => setLoading(false))
  }, [])

  if (loading) return <div className="loading"><div className="spinner"></div>Запуск бенчмарков...</div>
  if (!data?.results?.length) return <div className="error-message">Нет данных бенчмарков</div>

  const metrics = [
    { key: 'quickSort_priority_us', label: 'Quick Sort (приоритет)', color: 'text-accent' },
    { key: 'mergeSort_priority_us', label: 'Merge Sort (приоритет)', color: 'text-success' },
    { key: 'insertionSort_priority_us', label: 'Insertion Sort (приоритет)', color: 'text-warning' },
    { key: 'linearSearch_us', label: 'Linear Search', color: 'text-danger' },
    { key: 'binarySearch_us', label: 'Binary Search', color: 'text-purple-400' },
    { key: 'topN_sort_us', label: 'Top-N (Sort)', color: 'text-cyan-400' },
    { key: 'topN_bst_us', label: 'Top-N (BST)', color: 'text-orange-400' },
  ]

  return (
    <div className="flex flex-col gap-6">
      <div className="page-header flex items-center justify-between flex-wrap gap-4">
        <div>
          <h2 className="text-2xl font-semibold text-brand-fg tracking-tight">Бенчмарки производительности</h2>
          <p className="text-brand-fg-muted">Время выполнения в микросекундах (мкс)</p>
        </div>
      </div>

      <div className="card overflow-x-auto">
        <table>
          <thead>
            <tr>
              <th>Размер</th>
              {metrics.map(m => <th key={m.key} className={m.color}>{m.label}</th>)}
            </tr>
          </thead>
          <tbody>
            {data.results.map((row, idx) => (
              <tr key={idx} style={{ opacity: idx === data.results.length - 1 ? 0.7 : 1 }}>
                <td className="font-bold tabular-nums text-accent">{row.size.toLocaleString()}</td>
                {metrics.map(m => (
                  <td key={m.key} className="tabular-nums font-mono">
                    {row[m.key] != null ? row[m.key].toLocaleString() : '—'}
                  </td>
                ))}
              </tr>
            ))}
          </tbody>
        </table>
      </div>

      <div className="card">
        <div className="card-header">
          <h3 className="card-title">График: Сортировки по приоритету</h3>
        </div>
        <div className="card-body" style={{ height: '300px', display: 'flex', alignItems: 'flex-end', gap: '1rem', paddingBottom: '2rem' }}>
          {(() => {
            const allVals = data.results.flatMap(r => [r.quickSort_priority_us, r.mergeSort_priority_us, r.insertionSort_priority_us].filter(v => v != null))
            const maxVal = Math.max(...allVals, 1)
            return data.results.map((row, idx) => {
              const qH = Math.max((row.quickSort_priority_us || 0) / maxVal * 250, 4)
              const mH = Math.max((row.mergeSort_priority_us || 0) / maxVal * 250, 4)
              const iH = Math.max((row.insertionSort_priority_us || 0) / maxVal * 250, 4)
              const label = row.size >= 1000 ? (row.size/1000)+'k' : row.size
              return (
                <div key={idx} style={{ flex: 1, display: 'flex', flexDirection: 'column', alignItems: 'center', gap: '0.5rem', height: '100%' }}>
                  <div style={{ width: '100%', display: 'flex', flexDirection: 'column', alignItems: 'center', gap: '0.25rem', height: '100%', justifyContent: 'flex-end' }}>
                    <div style={{ width: '18px', height: qH + 'px', background: 'var(--accent)', borderRadius: '2px 2px 0 0', title: 'Quick: ' + row.quickSort_priority_us }}></div>
                    <div style={{ width: '18px', height: mH + 'px', background: 'var(--success)', borderRadius: '2px 2px 0 0', title: 'Merge: ' + row.mergeSort_priority_us, marginTop: '-2px' }}></div>
                    <div style={{ width: '18px', height: iH + 'px', background: 'var(--warning)', borderRadius: '2px 2px 0 0', title: 'Insertion: ' + row.insertionSort_priority_us, marginTop: '-2px' }}></div>
                  </div>
                  <span style={{ fontSize: '0.7rem', color: 'var(--brand-fg-subtle)' }}>{label}</span>
                </div>
              )
            })
          })()}
        </div>
        <div style={{ display: 'flex', gap: '1.5rem', justifyContent: 'center', marginTop: '0.5rem', fontSize: '0.8rem' }}>
          <span style={{ display: 'flex', alignItems: 'center', gap: '0.375rem' }}><span style={{ width: '12px', height: '12px', background: 'var(--accent)', borderRadius: '2px' }}></span> Quick Sort</span>
          <span style={{ display: 'flex', alignItems: 'center', gap: '0.375rem' }}><span style={{ width: '12px', height: '12px', background: 'var(--success)', borderRadius: '2px' }}></span> Merge Sort</span>
          <span style={{ display: 'flex', alignItems: 'center', gap: '0.375rem' }}><span style={{ width: '12px', height: '12px', background: 'var(--warning)', borderRadius: '2px' }}></span> Insertion Sort</span>
        </div>
      </div>
    </div>
  )
}

export default App