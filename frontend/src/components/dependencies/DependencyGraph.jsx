import { useMemo } from "react";
import { buildGraphLayout } from "../../utils/graphLayout.js";

export default function DependencyGraph({ tasks, edges }) {
  const layout = useMemo(() => buildGraphLayout(tasks, edges), [tasks, edges]);
  const tasksById = useMemo(
    () => new Map(tasks.map((task) => [task.id, task])),
    [tasks],
  );

  return (
    <div className="overflow-x-auto rounded-lg border border-border bg-sidebar/60">
      <svg
        width={layout.width}
        height={layout.height}
        viewBox={`0 0 ${layout.width} ${layout.height}`}
        role="img"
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
          const startX = source.x + layout.nodeWidth;
          const startY = source.y + layout.nodeHeight / 2;
          const endX = target.x;
          const endY = target.y + layout.nodeHeight / 2;
          const curve = Math.max(32, (endX - startX) / 2);
          const sourceTask = tasksById.get(edge.dependsOnId);
          const targetTask = tasksById.get(edge.taskId);

          return (
            <path
              key={`${edge.dependsOnId}-${edge.taskId}`}
              d={`M ${startX} ${startY} C ${startX + curve} ${startY}, ${endX - curve} ${endY}, ${endX} ${endY}`}
              fill="none"
              stroke="var(--color-accent)"
              strokeWidth="1.5"
              strokeOpacity="0.8"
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
          const label =
            task.name.length > 26 ? `${task.name.slice(0, 25)}…` : task.name;

          return (
            <g
              key={task.id}
              transform={`translate(${position.x} ${position.y})`}
            >
              <title>{`#${task.id}: ${task.name}`}</title>
              <rect
                width={layout.nodeWidth}
                height={layout.nodeHeight}
                rx="10"
                fill="var(--color-surface)"
                stroke="var(--color-border-hover)"
                strokeWidth="1.25"
              />
              <text
                x="14"
                y="26"
                fill="var(--color-ink-muted)"
                fontSize="11"
                fontWeight="500"
              >
                {`#${task.id} · Приоритет ${task.priority}`}
              </text>
              <text
                x="14"
                y="50"
                fill="var(--color-ink)"
                fontSize="13.5"
                fontWeight="600"
              >
                {label}
              </text>
            </g>
          );
        })}
      </svg>
    </div>
  );
}
