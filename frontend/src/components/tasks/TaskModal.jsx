import { useState } from 'react'
import Modal from '../Modal.jsx'

function createInitialForm(task) {
  if (!task) {
    return { name: '', priority: 5, deadline: '', tags: '', status: false }
  }
  return {
    name: task.name,
    priority: task.priority,
    deadline: task.deadline || '',
    tags: (task.tags || []).join(', '),
    status: Boolean(task.status),
  }
}

function TaskModalForm({ task, blockingTasks, submitting, onClose, onSubmit }) {
  const [formData, setFormData] = useState(() => createInitialForm(task))
  const locked = Boolean(task) && !task.status && blockingTasks.length > 0
  const blockingLabel = blockingTasks.map((item) => `#${item.id}`).join(', ')

  const handleSubmit = (event) => {
    event.preventDefault()
    onSubmit({
      name: formData.name.trim(),
      priority: Number(formData.priority),
      deadline: formData.deadline,
      status: formData.status,
      tags: formData.tags
        .split(',')
        .map((tag) => tag.trim())
        .filter(Boolean),
    })
  }

  return (
    <form onSubmit={handleSubmit}>
      <div className="p-5 flex flex-col gap-4">
        <label className="flex flex-col gap-1.5">
          <span className="text-xs font-medium text-ink-muted">Название *</span>
          <input
            type="text"
            required
            autoFocus
            value={formData.name}
            onChange={(event) =>
              setFormData((prev) => ({ ...prev, name: event.target.value }))
            }
            placeholder="Название задачи"
            className="h-9 px-3 rounded-lg bg-surface border border-border text-sm text-ink placeholder:text-ink-subtle"
          />
        </label>

        <div className="grid grid-cols-1 sm:grid-cols-2 gap-3.5">
          <label className="flex flex-col gap-1.5">
            <span className="text-xs font-medium text-ink-muted">Приоритет (1–10)</span>
            <select
              value={formData.priority}
              onChange={(event) =>
                setFormData((prev) => ({
                  ...prev,
                  priority: Number(event.target.value),
                }))
              }
              className="h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
            >
              {[10, 9, 8, 7, 6, 5, 4, 3, 2, 1].map((value) => (
                <option key={value} value={value}>
                  {value}
                </option>
              ))}
            </select>
          </label>

          <label className="flex flex-col gap-1.5">
            <span className="text-xs font-medium text-ink-muted">Дедлайн *</span>
            <input
              type="date"
              required
              value={formData.deadline}
              onChange={(event) =>
                setFormData((prev) => ({ ...prev, deadline: event.target.value }))
              }
              className="h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
            />
          </label>
        </div>

        <label className="flex flex-col gap-1.5">
          <span className="text-xs font-medium text-ink-muted">Теги (через запятую)</span>
          <input
            type="text"
            value={formData.tags}
            onChange={(event) =>
              setFormData((prev) => ({ ...prev, tags: event.target.value }))
            }
            placeholder="backend, urgent, api"
            className="h-9 px-3 rounded-lg bg-surface border border-border text-sm text-ink placeholder:text-ink-subtle"
          />
        </label>

        <label
          className={`inline-flex items-center gap-2 select-none pt-1 ${
            locked ? 'cursor-not-allowed' : 'cursor-pointer'
          }`}
        >
          <input
            type="checkbox"
            checked={formData.status}
            disabled={locked}
            onChange={(event) =>
              setFormData((prev) => ({ ...prev, status: event.target.checked }))
            }
            className="w-4 h-4 accent-accent rounded"
          />
          <span className={`text-sm ${locked ? 'text-ink-subtle' : 'text-ink'}`}>
            Выполнено
          </span>
          {locked && (
            <span className="text-xs text-ink-muted">· сначала выполните {blockingLabel}</span>
          )}
        </label>
      </div>

      <div className="flex items-center justify-end gap-2 px-5 py-3.5 bg-sidebar border-t border-border">
        <button
          type="button"
          onClick={onClose}
          className="h-9 px-3.5 rounded-lg text-sm font-medium bg-surface border border-border text-ink hover:bg-surface-soft transition-colors"
        >
          Отмена
        </button>
        <button
          type="submit"
          disabled={submitting}
          className="h-9 px-4 rounded-lg text-sm font-medium bg-accent text-white hover:bg-accent-hover disabled:opacity-50 transition-colors"
        >
          {submitting ? 'Сохранение…' : task ? 'Сохранить' : 'Создать'}
        </button>
      </div>
    </form>
  )
}

export default function TaskModal({
  open,
  task,
  blockingTasks = [],
  submitting,
  onClose,
  onSubmit,
}) {
  return (
    <Modal
      open={open}
      title={task ? 'Редактировать задачу' : 'Новая задача'}
      onClose={onClose}
    >
      {open && (
        <TaskModalForm
          key={task ? task.id : 'new'}
          task={task}
          blockingTasks={blockingTasks}
          submitting={submitting}
          onClose={onClose}
          onSubmit={onSubmit}
        />
      )}
    </Modal>
  )
}
