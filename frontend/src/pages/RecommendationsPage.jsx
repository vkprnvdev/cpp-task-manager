import { useEffect, useMemo, useState } from 'react'
import { CheckCircle2, ListOrdered } from 'lucide-react'
import { getDependencies, getRecommendations } from '../api/planning.js'
import EmptyState from '../components/EmptyState.jsx'
import PageHeader from '../components/PageHeader.jsx'
import PriorityBadge from '../components/PriorityBadge.jsx'
import DeadlineLabel from '../components/DeadlineLabel.jsx'

function PlanRow({ task, rank, prereqIds, tasksById }) {
  return (
    <div
      className={`flex flex-col sm:flex-row sm:items-center justify-between gap-2.5 px-4 py-3 border-b border-border last:border-b-0 ${
        task.status ? 'opacity-65' : ''
      }`}
    >
      <div className="flex items-start sm:items-center gap-3 min-w-0 flex-1">
        <span className="w-6 text-xs font-semibold text-accent tabular-nums shrink-0 pt-0.5 sm:pt-0">
          {rank}.
        </span>

        <div className="min-w-0 flex-1">
          <div className="flex items-center gap-2 flex-wrap">
            <span className="text-xs text-ink-subtle tabular-nums shrink-0">
              #{task.id}
            </span>
            <span
              className={`text-[15px] leading-snug break-words ${
                task.status ? 'text-ink-subtle line-through' : 'text-ink font-medium'
              }`}
            >
              {task.name}
            </span>
            {task.status && (
              <span className="inline-flex items-center px-2 py-0.5 rounded-md text-xs font-medium bg-done-bg text-done">
                Выполнено
              </span>
            )}
            {prereqIds.map((prereqId) => {
              const prereqTask = tasksById.get(prereqId)
              return (
                <span
                  key={prereqId}
                  title={prereqTask ? prereqTask.name : `Задача #${prereqId}`}
                  className="inline-flex items-center px-2 py-0.5 rounded-md text-xs bg-surface-soft text-ink-muted border border-border cursor-help"
                >
                  После #{prereqId}
                </span>
              )
            })}
          </div>

          {task.tags?.length > 0 && (
            <div className="flex flex-wrap gap-1.5 mt-1.5">
              {task.tags.map((tag, idx) => (
                <span
                  key={`${tag}-${idx}`}
                  className="inline-flex items-center px-2 py-0.5 rounded-md text-xs bg-tag-bg text-tag border border-tag-border"
                >
                  {tag}
                </span>
              ))}
            </div>
          )}
        </div>
      </div>

      <div className="flex items-center gap-2.5 pl-9 sm:pl-0 shrink-0">
        <PriorityBadge priority={task.priority} />
        <DeadlineLabel deadline={task.deadline} completed={task.status} />
      </div>
    </div>
  )
}

export default function RecommendationsPage() {
  const [tasks, setTasks] = useState([])
  const [edges, setEdges] = useState([])
  const [hideCompleted, setHideCompleted] = useState(false)
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState('')

  useEffect(() => {
    let active = true
    Promise.all([getRecommendations(), getDependencies()])
      .then(([recommendedTasks, dependencyEdges]) => {
        if (!active) return
        setTasks(recommendedTasks)
        setEdges(dependencyEdges)
      })
      .catch((err) => {
        if (active) setError(err.message || 'Не удалось загрузить план выполнения')
      })
      .finally(() => {
        if (active) setLoading(false)
      })
    return () => {
      active = false
    }
  }, [])

  const tasksById = useMemo(
    () => new Map(tasks.map((task) => [task.id, task])),
    [tasks],
  )

  const prerequisitesByTask = useMemo(() => {
    const map = new Map()
    edges.forEach((edge) => {
      if (!map.has(edge.taskId)) map.set(edge.taskId, [])
      map.get(edge.taskId).push(edge.dependsOnId)
    })
    return map
  }, [edges])

  const rankById = useMemo(
    () => new Map(tasks.map((task, index) => [task.id, index + 1])),
    [tasks],
  )

  // The server order stays as the row number; the sections only answer "can I start it now?"
  const sections = useMemo(() => {
    const isBlocked = (task) =>
      (prerequisitesByTask.get(task.id) || []).some((id) => {
        const prereq = tasksById.get(id)
        return prereq && !prereq.status
      })
    const all = [
      {
        key: 'ready',
        title: 'Можно делать сейчас',
        tasks: tasks.filter((task) => !task.status && !isBlocked(task)),
      },
      {
        key: 'waiting',
        title: 'Ждут других задач',
        tasks: tasks.filter((task) => !task.status && isBlocked(task)),
      },
      {
        key: 'done',
        title: 'Выполнено',
        tasks: hideCompleted ? [] : tasks.filter((task) => task.status),
      },
    ]
    return all.filter((section) => section.tasks.length > 0)
  }, [tasks, tasksById, prerequisitesByTask, hideCompleted])

  if (loading) {
    return (
      <div className="flex flex-col gap-5">
        <PageHeader
          title="План выполнения"
          subtitle="Рекомендованный порядок с учётом приоритетов и зависимостей"
        />
        <div className="bg-surface border border-border rounded-xl py-12 text-center text-sm text-ink-muted">
          Загрузка плана…
        </div>
      </div>
    )
  }

  if (error) {
    return (
      <div className="flex flex-col gap-5">
        <PageHeader
          title="План выполнения"
          subtitle="Рекомендованный порядок с учётом приоритетов и зависимостей"
        />
        <div
          role="alert"
          className="bg-danger-bg border border-danger/30 text-danger rounded-xl px-4 py-3 text-sm"
        >
          <strong>Ошибка загрузки:</strong> {error}
        </div>
      </div>
    )
  }

  return (
    <div className="flex flex-col gap-5">
      <PageHeader
        title="План выполнения"
        subtitle="Рекомендованный порядок с учётом приоритетов и зависимостей"
        actions={
          tasks.length > 0 && (
            <label className="inline-flex items-center gap-2 text-sm text-ink cursor-pointer select-none">
              <input
                type="checkbox"
                checked={hideCompleted}
                onChange={(event) => setHideCompleted(event.target.checked)}
                className="w-4 h-4 accent-accent rounded"
              />
              <span>Скрыть выполненные</span>
            </label>
          )
        }
      />

      {tasks.length === 0 ? (
        <EmptyState
          icon={ListOrdered}
          title="Нет задач для планирования"
          description="Добавьте задачи в разделе «Задачи», чтобы построить порядок выполнения."
        />
      ) : sections.length === 0 ? (
        <EmptyState
          icon={CheckCircle2}
          title="Все задачи выполнены"
          description="Снимите флажок «Скрыть выполненные», чтобы просмотреть весь список."
        />
      ) : (
        <div className="flex flex-col gap-6">
          {sections.map((section) => (
            <section key={section.key} aria-labelledby={`plan-${section.key}`}>
              <h2
                id={`plan-${section.key}`}
                className="text-sm font-semibold text-ink mb-2 flex items-baseline gap-2"
              >
                {section.title}
                <span className="text-xs font-normal text-ink-subtle tabular-nums">
                  {section.tasks.length}
                </span>
              </h2>
              <div className="bg-surface border border-border rounded-xl overflow-hidden">
                {section.tasks.map((task) => (
                  <PlanRow
                    key={task.id}
                    task={task}
                    rank={rankById.get(task.id)}
                    prereqIds={prerequisitesByTask.get(task.id) || []}
                    tasksById={tasksById}
                  />
                ))}
              </div>
            </section>
          ))}
        </div>
      )}
    </div>
  )
}
