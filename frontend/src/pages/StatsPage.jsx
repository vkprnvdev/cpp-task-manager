import { useEffect, useState } from 'react'
import { getStats } from '../api/planning.js'
import PageHeader from '../components/PageHeader.jsx'

function getBarColorClass(priority) {
  if (priority >= 8) return 'bg-priority-high'
  if (priority >= 4) return 'bg-priority-medium'
  return 'bg-priority-low'
}

export default function StatsPage() {
  const [stats, setStats] = useState(null)
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState('')

  useEffect(() => {
    let active = true
    getStats()
      .then((data) => {
        if (active) setStats(data)
      })
      .catch((err) => {
        if (active) setError(err.message || 'Не удалось загрузить статистику')
      })
      .finally(() => {
        if (active) setLoading(false)
      })
    return () => {
      active = false
    }
  }, [])

  if (loading) {
    return (
      <div className="flex flex-col gap-5">
        <PageHeader
          title="Статистика"
          subtitle="Обзор выполнения и распределение по приоритетам"
        />
        <div className="bg-surface border border-border rounded-xl py-12 text-center text-sm text-ink-muted">
          Загрузка статистики…
        </div>
      </div>
    )
  }

  if (error || !stats) {
    return (
      <div className="flex flex-col gap-5">
        <PageHeader
          title="Статистика"
          subtitle="Обзор выполнения и распределение по приоритетам"
        />
        <div
          role="alert"
          className="bg-danger-bg border border-danger/30 text-danger rounded-xl px-4 py-3 text-sm"
        >
          <strong>Не удалось загрузить статистику:</strong> {error}
        </div>
      </div>
    )
  }

  const percent = stats.total > 0 ? Math.round((stats.completed / stats.total) * 100) : 0
  const maxCount = Math.max(...Object.values(stats.byPriority || {}), 1)

  return (
    <div className="flex flex-col gap-5">
      <PageHeader
        title="Статистика"
        subtitle="Обзор выполнения и распределение по приоритетам"
      />

      <div className="grid grid-cols-1 sm:grid-cols-3 gap-4">
        <div className="bg-surface border border-border rounded-xl p-5">
          <p className="text-xs font-medium text-ink-muted">Всего задач</p>
          <p className="text-2xl font-semibold text-ink tabular-nums mt-1.5">
            {stats.total}
          </p>
        </div>

        <div className="bg-surface border border-border rounded-xl p-5">
          <p className="text-xs font-medium text-ink-muted">Выполнено</p>
          <p className="text-2xl font-semibold text-done tabular-nums mt-1.5">
            {stats.completed}
          </p>
        </div>

        <div className="bg-surface border border-border rounded-xl p-5">
          <p className="text-xs font-medium text-ink-muted">В работе</p>
          <p className="text-2xl font-semibold text-ink tabular-nums mt-1.5">
            {stats.pending}
          </p>
        </div>
      </div>

      <section className="bg-surface border border-border rounded-xl p-5">
        <div className="flex items-center justify-between gap-2 flex-wrap mb-2.5">
          <h2 className="text-sm font-semibold text-ink">Прогресс выполнения</h2>
          <span className="text-sm text-ink-muted tabular-nums">
            Выполнено {stats.completed} из {stats.total} · {percent}%
          </span>
        </div>
        <div className="w-full h-2.5 rounded-full bg-surface-soft overflow-hidden">
          <div
            className="h-full rounded-full bg-done transition-all duration-300"
            style={{ width: `${percent}%` }}
          />
        </div>
      </section>

      <section className="bg-surface border border-border rounded-xl p-5">
        <h2 className="text-sm font-semibold text-ink mb-4">
          Распределение по приоритетам
        </h2>
        <div className="flex flex-col gap-2.5">
          {[10, 9, 8, 7, 6, 5, 4, 3, 2, 1].map((priority) => {
            const count = stats.byPriority?.[priority] || 0
            const width = (count / maxCount) * 100
            return (
              <div key={priority} className="flex items-center gap-3">
                <span className="w-6 text-right text-xs font-medium text-ink-muted tabular-nums">
                  {priority}
                </span>
                <div className="flex-1 h-2.5 rounded-full bg-surface-soft overflow-hidden">
                  <div
                    className={`h-full rounded-full transition-all duration-300 ${getBarColorClass(priority)}`}
                    style={{ width: `${width}%` }}
                  />
                </div>
                <span className="w-8 text-right text-xs text-ink-muted tabular-nums">
                  {count}
                </span>
              </div>
            )
          })}
        </div>
      </section>
    </div>
  )
}
