import { useCallback, useEffect, useRef, useState } from 'react'
import { getStats } from './api/planning.js'
import Sidebar from './components/Sidebar.jsx'
import ToastList from './components/ToastList.jsx'
import DependenciesPage from './pages/DependenciesPage.jsx'
import RecommendationsPage from './pages/RecommendationsPage.jsx'
import StatsPage from './pages/StatsPage.jsx'
import TasksPage from './pages/TasksPage.jsx'

function App() {
  const [activePage, setActivePage] = useState('tasks')
  const [activeCount, setActiveCount] = useState(null)
  const [toasts, setToasts] = useState([])
  const mainRef = useRef(null)
  const hasMountedPage = useRef(false)
  const nextToastId = useRef(0)

  const showToast = useCallback((message, type = 'info') => {
    const id = ++nextToastId.current
    setToasts((prev) => [...prev, { id, message, type }])
    setTimeout(() => {
      setToasts((prev) => prev.filter((toast) => toast.id !== id))
    }, 4000)
  }, [])

  const dismissToast = useCallback((id) => {
    setToasts((prev) => prev.filter((toast) => toast.id !== id))
  }, [])

  const syncActiveCount = useCallback((knownCount) => {
    if (typeof knownCount === 'number') {
      setActiveCount(knownCount)
      return
    }
    getStats()
      .then((stats) => setActiveCount(stats.pending))
      .catch(() => {})
  }, [])

  useEffect(() => {
    let active = true
    getStats()
      .then((stats) => {
        if (active) setActiveCount(stats.pending)
      })
      .catch(() => {})
    return () => {
      active = false
    }
  }, [])

  useEffect(() => {
    if (!hasMountedPage.current) {
      hasMountedPage.current = true
      return
    }
    mainRef.current?.focus()
  }, [activePage])

  return (
    <div className="min-h-screen bg-surface text-ink flex flex-col min-[860px]:flex-row">
      <a
        href="#main-content"
        className="sr-only focus:not-sr-only focus:fixed focus:top-3 focus:left-3 focus:z-50 focus:px-3 focus:py-2 focus:rounded-lg focus:bg-surface focus:border focus:border-border focus:text-sm focus:text-ink"
      >
        Перейти к содержимому
      </a>

      <Sidebar
        activePage={activePage}
        onNavigate={setActivePage}
        activeCount={activeCount}
      />

      <main
        id="main-content"
        ref={mainRef}
        tabIndex={-1}
        className="flex-1 min-w-0 px-4 py-6 sm:px-8 sm:py-7 focus:outline-none"
      >
        <div className="max-w-4xl mx-auto">
          {activePage === 'tasks' && (
            <TasksPage showToast={showToast} onActiveCountSync={syncActiveCount} />
          )}
          {activePage === 'recommendations' && <RecommendationsPage />}
          {activePage === 'dependencies' && <DependenciesPage showToast={showToast} />}
          {activePage === 'stats' && <StatsPage />}
        </div>
      </main>

      <ToastList toasts={toasts} onDismiss={dismissToast} />
    </div>
  )
}

export default App
