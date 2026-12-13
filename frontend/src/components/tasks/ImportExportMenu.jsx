import { useEffect, useRef, useState } from 'react'
import { ChevronDown, Download, Upload } from 'lucide-react'

export default function ImportExportMenu({ onImport, onExport, importing, exporting }) {
  const fileInputRef = useRef(null)
  const menuRef = useRef(null)
  const [menuOpen, setMenuOpen] = useState(false)

  useEffect(() => {
    if (!menuOpen) return
    const handleOutside = (event) => {
      if (menuRef.current && !menuRef.current.contains(event.target)) {
        setMenuOpen(false)
      }
    }
    const handleKeyDown = (event) => {
      if (event.key === 'Escape') setMenuOpen(false)
    }
    document.addEventListener('mousedown', handleOutside)
    window.addEventListener('keydown', handleKeyDown)
    return () => {
      document.removeEventListener('mousedown', handleOutside)
      window.removeEventListener('keydown', handleKeyDown)
    }
  }, [menuOpen])

  const handleFileChange = (event) => {
    const file = event.target.files?.[0]
    if (file) onImport(file)
    event.target.value = ''
  }

  const handleExportClick = (format) => {
    setMenuOpen(false)
    onExport(format)
  }

  return (
    <div className="flex items-center gap-2">
      <input
        ref={fileInputRef}
        type="file"
        accept=".json,.csv"
        onChange={handleFileChange}
        className="hidden"
        aria-label="Выбрать файл JSON или CSV для импорта"
      />
      <button
        type="button"
        onClick={() => fileInputRef.current?.click()}
        disabled={importing}
        className="inline-flex items-center gap-1.5 h-9 px-3 rounded-lg text-sm font-medium bg-surface border border-border text-ink hover:bg-surface-soft hover:border-border-hover disabled:opacity-50 transition-colors"
      >
        <Upload size={15} aria-hidden="true" />
        <span>{importing ? 'Импорт…' : 'Импорт'}</span>
      </button>

      <div ref={menuRef} className="relative">
        <button
          type="button"
          onClick={() => setMenuOpen((prev) => !prev)}
          disabled={exporting}
          aria-expanded={menuOpen}
          aria-haspopup="menu"
          className="inline-flex items-center gap-1.5 h-9 px-3 rounded-lg text-sm font-medium bg-surface border border-border text-ink hover:bg-surface-soft hover:border-border-hover disabled:opacity-50 transition-colors"
        >
          <Download size={15} aria-hidden="true" />
          <span>{exporting ? 'Экспорт…' : 'Экспорт'}</span>
          <ChevronDown size={14} className="text-ink-muted" aria-hidden="true" />
        </button>

        {menuOpen && (
          <div
            role="menu"
            className="absolute right-0 mt-1.5 w-36 bg-surface border border-border rounded-lg shadow-md py-1 z-30"
          >
            <button
              type="button"
              role="menuitem"
              onClick={() => handleExportClick('csv')}
              className="w-full text-left px-3 py-1.5 text-sm text-ink hover:bg-surface-soft transition-colors"
            >
              Экспорт CSV
            </button>
            <button
              type="button"
              role="menuitem"
              onClick={() => handleExportClick('json')}
              className="w-full text-left px-3 py-1.5 text-sm text-ink hover:bg-surface-soft transition-colors"
            >
              Экспорт JSON
            </button>
          </div>
        )}
      </div>
    </div>
  )
}
