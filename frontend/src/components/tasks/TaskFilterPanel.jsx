export default function TaskFilterPanel({ filters, onChange, onApply, onReset, loading }) {
  const updateField = (field, value) => {
    onChange({ ...filters, [field]: value })
  }

  const handleSubmit = (event) => {
    event.preventDefault()
    onApply()
  }

  return (
    <form
      onSubmit={handleSubmit}
      className="bg-sidebar border border-border rounded-xl p-4"
    >
      <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-3.5">
        <label className="flex flex-col gap-1 min-w-0">
          <span className="text-xs font-medium text-ink-muted">Статус</span>
          <select
            value={filters.status}
            onChange={(event) => updateField('status', event.target.value)}
            className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
          >
            <option value="">Любой статус</option>
            <option value="false">Активные</option>
            <option value="true">Выполненные</option>
          </select>
        </label>

        <label className="flex flex-col gap-1 min-w-0">
          <span className="text-xs font-medium text-ink-muted">Приоритет от</span>
          <input
            type="number"
            min="1"
            max="10"
            value={filters.minPriority}
            onChange={(event) => updateField('minPriority', event.target.value)}
            placeholder="1"
            className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink placeholder:text-ink-subtle"
          />
        </label>

        <label className="flex flex-col gap-1 min-w-0">
          <span className="text-xs font-medium text-ink-muted">Приоритет до</span>
          <input
            type="number"
            min="1"
            max="10"
            value={filters.maxPriority}
            onChange={(event) => updateField('maxPriority', event.target.value)}
            placeholder="10"
            className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink placeholder:text-ink-subtle"
          />
        </label>

        <label className="flex flex-col gap-1 min-w-0">
          <span className="text-xs font-medium text-ink-muted">Дедлайн с</span>
          <input
            type="date"
            value={filters.deadlineFrom}
            onChange={(event) => updateField('deadlineFrom', event.target.value)}
            className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
          />
        </label>

        <label className="flex flex-col gap-1 min-w-0">
          <span className="text-xs font-medium text-ink-muted">Дедлайн по</span>
          <input
            type="date"
            value={filters.deadlineTo}
            onChange={(event) => updateField('deadlineTo', event.target.value)}
            className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
          />
        </label>

        <label className="flex flex-col gap-1 min-w-0">
          <span className="text-xs font-medium text-ink-muted">Тег</span>
          <input
            type="text"
            value={filters.tag}
            onChange={(event) => updateField('tag', event.target.value)}
            placeholder="Например, backend"
            className="w-full min-w-0 h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink placeholder:text-ink-subtle"
          />
        </label>
      </div>

      <div className="flex items-center justify-end gap-2 mt-4">
        <button
          type="button"
          onClick={onReset}
          disabled={loading}
          className="h-8 px-3 rounded-lg text-sm font-medium bg-surface border border-border text-ink-muted hover:text-ink hover:bg-surface-soft transition-colors"
        >
          Сбросить
        </button>
        <button
          type="submit"
          disabled={loading}
          className="h-8 px-3.5 rounded-lg text-sm font-medium bg-accent text-white hover:bg-accent-hover disabled:opacity-50 transition-colors"
        >
          {loading ? 'Применение…' : 'Применить'}
        </button>
      </div>
    </form>
  )
}
