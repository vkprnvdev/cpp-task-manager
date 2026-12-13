import { useEffect, useRef, useState } from 'react'
import { ArrowUpDown, Award, Search, SlidersHorizontal, X } from 'lucide-react'

export default function TaskToolbar({
  searchMode,
  searchValue,
  onSearchModeChange,
  onSearchValueChange,
  onSearchSubmit,
  onSearchClear,
  sortConfig,
  isSortActive,
  onApplySort,
  onResetSort,
  filterOpen,
  activeFilterCount,
  onToggleFilter,
  topNOpen,
  isTopNActive,
  topNConfig,
  onToggleTopN,
  onApplyTopN,
}) {
  const sortPopoverRef = useRef(null)
  const [sortOpen, setSortOpen] = useState(false)
  const [draftSort, setDraftSort] = useState(sortConfig)
  const [topNInput, setTopNInput] = useState(String(topNConfig.n))
  const [topNMethod, setTopNMethod] = useState(topNConfig.method)
  const [topNError, setTopNError] = useState('')

  useEffect(() => {
    if (!sortOpen) return
    const handleOutside = (event) => {
      if (sortPopoverRef.current && !sortPopoverRef.current.contains(event.target)) {
        setSortOpen(false)
      }
    }
    const handleKeyDown = (event) => {
      if (event.key === 'Escape') setSortOpen(false)
    }
    document.addEventListener('mousedown', handleOutside)
    window.addEventListener('keydown', handleKeyDown)
    return () => {
      document.removeEventListener('mousedown', handleOutside)
      window.removeEventListener('keydown', handleKeyDown)
    }
  }, [sortOpen])

  const handleToggleSortPopover = () => {
    if (!sortOpen) setDraftSort(sortConfig)
    setSortOpen((prev) => !prev)
  }

  const handleSearchFormSubmit = (event) => {
    event.preventDefault()
    onSearchSubmit()
  }

  const handleSortSubmit = (event) => {
    event.preventDefault()
    setSortOpen(false)
    onApplySort(draftSort)
  }

  const handleTopNSubmit = (event) => {
    event.preventDefault()
    const count = Number(topNInput)
    if (!Number.isInteger(count) || count < 1) {
      setTopNError('Введите целое число от 1.')
      return
    }
    setTopNError('')
    onApplyTopN(count, topNMethod)
  }

  return (
    <div className="flex flex-col gap-2.5">
      <div className="flex flex-wrap items-center gap-2">
        <form
          onSubmit={handleSearchFormSubmit}
          className="flex-1 min-w-[260px] flex items-center h-9 bg-surface border border-border rounded-lg focus-within:border-border-hover overflow-hidden"
        >
          <div className="flex items-center gap-0.5 pl-1.5 pr-1 border-r border-border shrink-0">
            <button
              type="button"
              onClick={() => onSearchModeChange('name')}
              className={`px-2 py-1 rounded text-xs font-medium transition-colors ${
                searchMode === 'name'
                  ? 'bg-surface-soft text-ink'
                  : 'text-ink-muted hover:text-ink'
              }`}
            >
              Название
            </button>
            <button
              type="button"
              onClick={() => onSearchModeChange('id')}
              className={`px-2 py-1 rounded text-xs font-medium transition-colors ${
                searchMode === 'id'
                  ? 'bg-surface-soft text-ink'
                  : 'text-ink-muted hover:text-ink'
              }`}
            >
              ID
            </button>
          </div>

          <input
            type={searchMode === 'id' ? 'number' : 'text'}
            min={searchMode === 'id' ? '1' : undefined}
            step={searchMode === 'id' ? '1' : undefined}
            value={searchValue}
            onChange={(event) => onSearchValueChange(event.target.value)}
            placeholder={
              searchMode === 'id' ? 'Поиск по ID задачи…' : 'Поиск по названию…'
            }
            aria-label={searchMode === 'id' ? 'Поиск по ID задачи' : 'Поиск по названию'}
            className="flex-1 min-w-0 h-full px-2.5 text-sm text-ink placeholder:text-ink-subtle bg-transparent border-0 focus:outline-none"
          />

          {searchValue && (
            <button
              type="button"
              onClick={onSearchClear}
              aria-label="Очистить поиск"
              className="w-7 h-7 flex items-center justify-center text-ink-subtle hover:text-ink shrink-0"
            >
              <X size={14} aria-hidden="true" />
            </button>
          )}

          <button
            type="submit"
            aria-label="Найти"
            className="h-full px-2.5 text-ink-muted hover:text-ink hover:bg-surface-soft border-l border-border flex items-center justify-center shrink-0 transition-colors"
          >
            <Search size={15} aria-hidden="true" />
          </button>
        </form>

        <div ref={sortPopoverRef} className="relative">
          <button
            type="button"
            onClick={handleToggleSortPopover}
            aria-expanded={sortOpen}
            className={`inline-flex items-center gap-1.5 h-9 px-3 rounded-lg text-sm font-medium border transition-colors ${
              isSortActive
                ? 'bg-accent-soft border-accent/30 text-accent'
                : 'bg-surface border-border text-ink hover:bg-surface-soft hover:border-border-hover'
            }`}
          >
            <ArrowUpDown size={15} aria-hidden="true" />
            <span>Сортировка</span>
          </button>

          {sortOpen && (
            <form
              onSubmit={handleSortSubmit}
              className="absolute left-0 sm:left-auto sm:right-0 mt-1.5 w-72 bg-surface border border-border rounded-xl shadow-md p-3.5 z-30 flex flex-col gap-3"
            >
              <label className="flex flex-col gap-1 text-xs font-medium text-ink-muted">
                <span>Поле</span>
                <select
                  value={draftSort.field}
                  onChange={(event) =>
                    setDraftSort((prev) => ({ ...prev, field: event.target.value }))
                  }
                  className="h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
                >
                  <option value="priority">Приоритет</option>
                  <option value="deadline">Дедлайн</option>
                  <option value="name">Название</option>
                </select>
              </label>

              <label className="flex flex-col gap-1 text-xs font-medium text-ink-muted">
                <span>Направление</span>
                <select
                  value={draftSort.direction}
                  onChange={(event) =>
                    setDraftSort((prev) => ({ ...prev, direction: event.target.value }))
                  }
                  className="h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
                >
                  <option value="desc">По убыванию</option>
                  <option value="asc">По возрастанию</option>
                </select>
              </label>

              <label className="flex flex-col gap-1 text-xs font-medium text-ink-muted">
                <span>Алгоритм</span>
                <select
                  value={draftSort.method}
                  onChange={(event) =>
                    setDraftSort((prev) => ({ ...prev, method: event.target.value }))
                  }
                  className="h-9 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
                >
                  <option value="quick">Быстрая (Quick Sort)</option>
                  <option value="merge">Слиянием (Merge Sort)</option>
                  <option value="insertion">Вставками (Insertion Sort)</option>
                </select>
              </label>

              <div className="flex items-center justify-end gap-2 pt-1">
                {isSortActive && (
                  <button
                    type="button"
                    onClick={() => {
                      setSortOpen(false)
                      onResetSort()
                    }}
                    className="h-8 px-2.5 rounded-lg text-xs font-medium text-ink-muted hover:text-ink hover:bg-surface-soft transition-colors"
                  >
                    Сбросить
                  </button>
                )}
                <button
                  type="submit"
                  className="h-8 px-3 rounded-lg text-xs font-medium bg-accent text-white hover:bg-accent-hover transition-colors"
                >
                  Применить
                </button>
              </div>
            </form>
          )}
        </div>

        <button
          type="button"
          onClick={onToggleFilter}
          aria-expanded={filterOpen}
          className={`inline-flex items-center gap-1.5 h-9 px-3 rounded-lg text-sm font-medium border transition-colors ${
            filterOpen || activeFilterCount > 0
              ? 'bg-accent-soft border-accent/30 text-accent'
              : 'bg-surface border-border text-ink hover:bg-surface-soft hover:border-border-hover'
          }`}
        >
          <SlidersHorizontal size={15} aria-hidden="true" />
          <span>Фильтры</span>
          {activeFilterCount > 0 && (
            <span className="inline-flex items-center justify-center min-w-[18px] h-[18px] px-1 rounded-full text-[11px] font-semibold bg-accent text-white tabular-nums">
              {activeFilterCount}
            </span>
          )}
        </button>

        <button
          type="button"
          onClick={onToggleTopN}
          aria-expanded={topNOpen}
          className={`inline-flex items-center gap-1.5 h-9 px-3 rounded-lg text-sm font-medium border transition-colors ${
            topNOpen || isTopNActive
              ? 'bg-accent-soft border-accent/30 text-accent'
              : 'bg-surface border-border text-ink hover:bg-surface-soft hover:border-border-hover'
          }`}
        >
          <Award size={15} aria-hidden="true" />
          <span>Топ-N</span>
        </button>
      </div>

      {topNOpen && (
        <form
          onSubmit={handleTopNSubmit}
          className="bg-sidebar border border-border rounded-xl px-3.5 py-2.5 flex flex-wrap items-center gap-3"
        >
          <label className="flex items-center gap-2 text-sm text-ink-muted">
            <span>Количество N</span>
            <input
              type="number"
              min="1"
              step="1"
              value={topNInput}
              onChange={(event) => {
                setTopNInput(event.target.value)
                setTopNError('')
              }}
              className="w-20 h-8 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink tabular-nums"
            />
          </label>

          <label className="flex items-center gap-2 text-sm text-ink-muted">
            <span>Метод</span>
            <select
              value={topNMethod}
              onChange={(event) => setTopNMethod(event.target.value)}
              className="h-8 px-2.5 rounded-lg bg-surface border border-border text-sm text-ink"
            >
              <option value="sort">Полная сортировка (Sort)</option>
              <option value="bst">Дерево поиска (BST)</option>
            </select>
          </label>

          <button
            type="submit"
            className="h-8 px-3 rounded-lg text-xs font-medium bg-accent text-white hover:bg-accent-hover transition-colors"
          >
            Показать
          </button>

          {topNError && (
            <span className="text-xs text-danger" role="alert">
              {topNError}
            </span>
          )}
        </form>
      )}
    </div>
  )
}
