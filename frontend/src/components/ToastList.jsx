import { X } from 'lucide-react'

function getToastClasses(type) {
  if (type === 'success') return 'bg-done-bg text-done border-done/25'
  if (type === 'error') return 'bg-danger-bg text-danger border-danger/30'
  return 'bg-surface text-ink border-border'
}

export default function ToastList({ toasts, onDismiss }) {
  if (toasts.length === 0) return null

  return (
    <div
      className="fixed bottom-5 right-5 z-50 flex flex-col gap-2 max-w-sm w-[calc(100vw-2.5rem)] sm:w-auto pointer-events-none"
      aria-live="polite"
      aria-relevant="additions"
    >
      {toasts.map((toast) => (
        <div
          key={toast.id}
          className={`pointer-events-auto flex items-center justify-between gap-3 px-3.5 py-2.5 rounded-lg border shadow-sm text-sm ${getToastClasses(toast.type)}`}
        >
          <span>{toast.message}</span>
          {onDismiss && (
            <button
              type="button"
              onClick={() => onDismiss(toast.id)}
              aria-label="Закрыть уведомление"
              className="opacity-70 hover:opacity-100 shrink-0"
            >
              <X size={15} aria-hidden="true" />
            </button>
          )}
        </div>
      ))}
    </div>
  )
}
