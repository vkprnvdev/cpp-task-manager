export default function PageHeader({ title, subtitle, actions }) {
  return (
    <header className="flex items-start sm:items-center justify-between gap-4 flex-wrap pb-4 border-b border-border">
      <div className="min-w-0">
        <h1 className="text-[22px] font-semibold tracking-tight text-ink leading-snug">
          {title}
        </h1>
        {subtitle && (
          <p className="text-sm text-ink-muted mt-0.5">{subtitle}</p>
        )}
      </div>
      {actions && (
        <div className="flex items-center gap-2 flex-wrap">{actions}</div>
      )}
    </header>
  )
}
