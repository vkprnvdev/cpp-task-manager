export default function EmptyState({ icon: Icon, title, description, action }) {
  return (
    <div className="bg-surface border border-border rounded-xl py-10 px-6 text-center flex flex-col items-center">
      {Icon && (
        <div className="w-10 h-10 rounded-full bg-surface-soft text-ink-muted flex items-center justify-center mb-3">
          <Icon size={20} aria-hidden="true" />
        </div>
      )}
      <p className="text-sm font-medium text-ink">{title}</p>
      {description && (
        <p className="text-sm text-ink-muted mt-1 max-w-md">{description}</p>
      )}
      {action && <div className="mt-4">{action}</div>}
    </div>
  )
}
