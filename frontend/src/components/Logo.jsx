// A checked task dropping into a basin ("тазик"): done tasks go into the basin
export function LogoMark({ className = "" }) {
  return (
    <svg
      viewBox="0 0 24 24"
      fill="none"
      stroke="currentColor"
      strokeWidth="1.75"
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      className={className}
    >
      <path d="M3 13.5h18" />
      <path d="M4.8 13.5l1.7 5.6c.25.8.95 1.3 1.75 1.3h7.5c.8 0 1.5-.5 1.75-1.3l1.7-5.6" />
      <g transform="rotate(-18 12.5 6.5)">
        <rect x="9" y="3" width="7" height="7" rx="1.8" fill="currentColor" stroke="none" />
        <path d="M10.9 6.6l1.3 1.3 2.3-2.5" stroke="var(--color-surface, #fff)" strokeWidth="1.5" />
      </g>
    </svg>
  );
}

// The double-struck Z of the name is drawn, because fonts render the ℤ character very differently.
// The tinted band between the two diagonals keeps the "double" visible at small sizes.
function DoubleZ() {
  return (
    <svg
      viewBox="0 0 12 14"
      fill="none"
      stroke="currentColor"
      strokeWidth="1.4"
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      className="h-[0.74em] w-[0.68em] mx-[0.03em] text-accent"
    >
      <path d="M8 1h3L4 13H1z" fill="currentColor" fillOpacity="0.18" stroke="none" />
      <path d="M1 1h10" />
      <path d="M1 13h10" />
      <path d="M8 1L1 13" />
      <path d="M11 1L4 13" />
    </svg>
  );
}

export default function Logo() {
  return (
    <span className="flex items-center gap-2.5 min-w-0 text-accent">
      <LogoMark className="w-7 h-7 shrink-0" />
      <span
        role="img"
        aria-label="taℤik"
        className="inline-flex items-baseline text-[21px] font-semibold tracking-tight text-ink"
      >
        <span aria-hidden="true">ta</span>
        <DoubleZ />
        <span aria-hidden="true">ik</span>
      </span>
    </span>
  );
}
