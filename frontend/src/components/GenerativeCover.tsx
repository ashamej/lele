import React, { useMemo } from 'react';

export interface GenerativeCoverProps {
  readonly seed: string;
  readonly className?: string;
}

const hashSeed = (input: string): number => {
  let h = 2166136261;
  for (let i = 0; i < input.length; i++) {
    h ^= input.charCodeAt(i);
    h = Math.imul(h, 16777619);
  }
  return Math.abs(h);
};

export const GenerativeCover: React.FC<GenerativeCoverProps> = ({ seed, className = '' }) => {
  const variant = useMemo(() => {
    const h = hashSeed(seed || 'lele-pulse');
    return {
      rot: (h % 4) * 90,
      circleX: 28 + (h % 44),
      circleY: 28 + ((h >> 4) % 44),
      mode: h % 3,
    };
  }, [seed]);

  return (
    <div
      className={`relative overflow-hidden bg-surface-alt dark:bg-surface-alt ${className}`}
      aria-hidden="true"
    >
      <svg
        viewBox="0 0 100 100"
        className="h-full w-full"
        style={{ transform: `rotate(${variant.rot}deg)` }}
      >
        <rect width="100" height="100" fill="var(--bg-surface-alt)" />
        {variant.mode === 0 && (
          <>
            <path d="M0 0 H62 A38 38 0 0 1 24 62 H0 Z" fill="var(--accent-primary)" />
            <path d="M46 100 L68 48 L100 38 V100 Z" fill="var(--accent-clash)" />
            <circle cx="54" cy="52" r="14" fill="var(--accent-highlight)" stroke="var(--bg-surface)" strokeWidth="4" />
          </>
        )}
        {variant.mode === 1 && (
          <>
            <rect x="0" y="0" width="54" height="58" rx="18" fill="var(--accent-clash)" />
            <circle cx="72" cy="70" r="32" fill="var(--accent-primary)" />
            <rect x="52" y="14" width="32" height="32" rx="8" fill="var(--accent-highlight)" stroke="var(--bg-surface)" strokeWidth="4" />
          </>
        )}
        {variant.mode === 2 && (
          <>
            <polygon points="0,100 0,24 76,100" fill="var(--accent-primary)" />
            <circle cx={variant.circleX} cy={variant.circleY} r="24" fill="var(--accent-clash)" />
            <circle cx="74" cy="28" r="13" fill="var(--accent-highlight)" />
          </>
        )}
      </svg>
    </div>
  );
};

export default GenerativeCover;
