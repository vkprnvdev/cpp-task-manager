import { useEffect, useMemo, useRef, useState } from "react";
import { buildGraphLayout } from "../../utils/graphLayout.js";
import { plural } from "../../utils/plural.js";

// Everything the task waits for (upstream) and everything that waits for it (downstream)
function collectChain(startId, edges) {
  const prerequisites = new Map();
  const dependents = new Map();
  edges.forEach((edge) => {
    if (!prerequisites.has(edge.taskId)) prerequisites.set(edge.taskId, []);
    prerequisites.get(edge.taskId).push(edge.dependsOnId);
    if (!dependents.has(edge.dependsOnId)) dependents.set(edge.dependsOnId, []);
    dependents.get(edge.dependsOnId).push(edge.taskId);
  });

  const walk = (links) => {
    const seen = new Set();
    const queue = [startId];
    while (queue.length > 0) {
      const id = queue.shift();
      (links.get(id) || []).forEach((next) => {
        if (!seen.has(next)) {
          seen.add(next);
          queue.push(next);
        }
      });
    }
    return seen;
  };

  const before = walk(prerequisites);
  const after = walk(dependents);
  const nodes = new Set([startId, ...before, ...after]);
  return { nodes, before: before.size, after: after.size };
}

export default function DependencyGraph({ tasks, edges }) {
  const [selectedId, setSelectedId] = useState(null);
  const [availableWidth, setAvailableWidth] = useState(800);
  const scrollRef = useRef(null);
  const layout = useMemo(
    () => buildGraphLayout(tasks, edges, availableWidth),
    [tasks, edges, availableWidth],
  );

  // Node width follows the block width, so the scheme fits the screen whenever it can
  useEffect(() => {
    const box = scrollRef.current;
    if (!box) return undefined;
    const observer = new ResizeObserver(([entry]) => {
      setAvailableWidth(Math.round(entry.contentRect.width));
    });
    observer.observe(box);
    return () => observer.disconnect();
  }, []);
  const tasksById = useMemo(
    () => new Map(tasks.map((task) => [task.id, task])),
    [tasks],
  );
  const activeId = tasksById.has(selectedId) ? selectedId : null;
  const chain = useMemo(
    () => (activeId === null ? null : collectChain(activeId, edges)),
    [activeId, edges],
  );

  const [dragging, setDragging] = useState(false);
  const drag = useRef(null);
  const clickAfterDrag = useRef(false);

  const toggle = (id) => {
    // Releasing the mouse after dragging the scheme is not a click on a task
    if (clickAfterDrag.current) {
      clickAfterDrag.current = false;
      return;
    }
    setSelectedId((current) => (current === id ? null : id));
  };

  // A wide scheme is centred, like its top rows; on a phone it would otherwise open on an empty edge
  useEffect(() => {
    const box = scrollRef.current;
    if (box) box.scrollLeft = (box.scrollWidth - box.clientWidth) / 2;
  }, [layout.width]);

  // Drag the scheme like a map instead of reaching for the scrollbar
  const startDrag = (event) => {
    // A drag that ended on an empty spot never reached a task, so its flag must not eat the next click
    clickAfterDrag.current = false;
    const box = scrollRef.current;
    if (event.button !== 0 || box.scrollWidth <= box.clientWidth) return;
    drag.current = { x: event.clientX, left: box.scrollLeft, moved: false };
  };
  const moveDrag = (event) => {
    if (!drag.current) return;
    const dx = event.clientX - drag.current.x;
    if (!drag.current.moved && Math.abs(dx) > 4) {
      drag.current.moved = true;
      setDragging(true);
    }
    if (drag.current.moved) scrollRef.current.scrollLeft = drag.current.left - dx;
  };
  const endDrag = () => {
    if (!drag.current) return;
    clickAfterDrag.current = drag.current.moved;
    drag.current = null;
    setDragging(false);
  };

  return (
    <div className="rounded-lg border border-border bg-sidebar/60">
      <div
        ref={scrollRef}
        className={`overflow-x-auto select-none ${dragging ? "cursor-grabbing" : ""}`}
        onPointerDown={startDrag}
        onPointerMove={moveDrag}
        onPointerUp={endDrag}
        onPointerLeave={endDrag}
      >
        <svg
          width={layout.width}
          height={layout.height}
          className="mx-auto"
          viewBox={`0 0 ${layout.width} ${layout.height}`}
          role="group"
          aria-label="Граф зависимостей задач. Стрелка ведёт от обязательной задачи к задаче, которая от неё зависит."
        >
          <defs>
            <marker
              id="dependency-arrow"
              markerWidth="9"
              markerHeight="9"
              refX="8"
              refY="4.5"
              orient="auto"
              markerUnits="strokeWidth"
            >
              <path d="M 0 0 L 9 4.5 L 0 9 z" fill="var(--color-accent)" />
            </marker>
          </defs>

          {layout.edges.map((edge) => {
            const source = layout.positions.get(edge.dependsOnId);
            const target = layout.positions.get(edge.taskId);
            const startX = source.x + layout.nodeWidth / 2;
            const startY = source.y + layout.nodeHeight;
            const endX = target.x + layout.nodeWidth / 2;
            const endY = target.y;
            const curve = Math.max(24, (endY - startY) / 2);
            const sourceTask = tasksById.get(edge.dependsOnId);
            const targetTask = tasksById.get(edge.taskId);
            const inChain =
              chain && chain.nodes.has(edge.dependsOnId) && chain.nodes.has(edge.taskId);

            return (
              <path
                key={`${edge.dependsOnId}-${edge.taskId}`}
                d={`M ${startX} ${startY} C ${startX} ${startY + curve}, ${endX} ${endY - curve}, ${endX} ${endY}`}
                fill="none"
                stroke="var(--color-accent)"
                strokeWidth={inChain ? 2.25 : 1.5}
                strokeOpacity={chain ? (inChain ? 1 : 0.15) : 0.8}
                markerEnd="url(#dependency-arrow)"
              >
                <title>
                  {`${sourceTask?.name || edge.dependsOnId} → ${targetTask?.name || edge.taskId}`}
                </title>
              </path>
            );
          })}

          {tasks.map((task) => {
            const position = layout.positions.get(task.id);
            const lines = layout.labels.get(task.id);
            const isSelected = task.id === activeId;
            const dimmed = chain && !chain.nodes.has(task.id);
            const done = task.status;

            return (
              <g
                key={task.id}
                transform={`translate(${position.x} ${position.y})`}
                role="button"
                tabIndex={0}
                aria-pressed={isSelected}
                aria-label={`Задача #${task.id} ${task.name}: показать её цепочку`}
                onClick={() => toggle(task.id)}
                onKeyDown={(event) => {
                  if (event.key === "Enter" || event.key === " ") {
                    event.preventDefault();
                    toggle(task.id);
                  }
                }}
                opacity={dimmed ? 0.3 : 1}
                className="cursor-pointer outline-none focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-accent"
              >
                <title>{`#${task.id}: ${task.name}`}</title>
                <rect
                  width={layout.nodeWidth}
                  height={layout.nodeHeight}
                  rx="10"
                  fill={
                    isSelected
                      ? "var(--color-accent-soft)"
                      : done
                        ? "var(--color-surface-soft)"
                        : "var(--color-surface)"
                  }
                  stroke={
                    isSelected || (chain && !dimmed)
                      ? "var(--color-accent)"
                      : "var(--color-border-hover)"
                  }
                  strokeWidth={isSelected ? 2 : 1.25}
                  strokeDasharray={done && !isSelected ? "4 3" : undefined}
                />
                <text
                  x="12"
                  y="22"
                  fill={done ? "var(--color-done)" : "var(--color-ink-muted)"}
                  fontSize="11"
                  fontWeight="500"
                >
                  {done
                    ? `#${task.id} · Выполнена`
                    : `#${task.id} · Приоритет ${task.priority}`}
                </text>
                <text
                  fill={done ? "var(--color-ink-muted)" : "var(--color-ink)"}
                  fontSize="13"
                  fontWeight="600"
                >
                  {lines.map((line, index) => (
                    <tspan key={index} x="12" y={42 + index * layout.lineHeight}>
                      {line}
                    </tspan>
                  ))}
                </text>
              </g>
            );
          })}
        </svg>
      </div>
      <p className="px-3 py-2 text-xs text-ink-muted border-t border-border" aria-live="polite">
        {chain
          ? `Задача #${activeId}: ждёт ${chain.before} ${plural(chain.before, ["задачу", "задачи", "задач"])}, её ждут ${chain.after}. Нажмите ещё раз, чтобы снять выделение.`
          : "Нажмите на задачу, чтобы подсветить её цепочку: что она ждёт и кто ждёт её."}
      </p>
    </div>
  );
}
