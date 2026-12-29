import { useCallback, useEffect, useState } from 'react';
import { flushSync } from 'react-dom';
import { PaletteKey, ThemeMode } from '../types/music';

interface RippleTarget {
  readonly mode?: ThemeMode;
  readonly palette?: PaletteKey;
}

interface ViewTransitionLike {
  readonly ready: Promise<void>;
  readonly finished: Promise<void>;
}

const STORAGE_MODE = 'lele-theme-mode';
const STORAGE_PALETTE = 'lele-theme-palette';

const readInitialMode = (): ThemeMode => {
  try {
    const saved = localStorage.getItem(STORAGE_MODE);
    if (saved === 'dark' || saved === 'light') return saved;
  } catch {
    // ignore storage errors
  }
  return 'light';
};

const readInitialPalette = (): PaletteKey => {
  try {
    const saved = localStorage.getItem(STORAGE_PALETTE);
    if (saved === 'mint' || saved === 'ultramarine' || saved === 'seasalt') return saved;
  } catch {
    // ignore storage errors
  }
  return 'mint';
};

const applyDomTheme = (mode: ThemeMode, palette: PaletteKey) => {
  const root = document.documentElement;
  root.dataset.palette = palette;
  if (mode === 'dark') {
    root.classList.add('dark');
  } else {
    root.classList.remove('dark');
  }
};

export const useThemeRipple = () => {
  const [mode, setMode] = useState<ThemeMode>(readInitialMode);
  const [palette, setPalette] = useState<PaletteKey>(readInitialPalette);

  useEffect(() => {
    applyDomTheme(mode, palette);
    try {
      localStorage.setItem(STORAGE_MODE, mode);
      localStorage.setItem(STORAGE_PALETTE, palette);
    } catch {
      // ignore storage errors
    }
  }, [mode, palette]);

  const spawnRing = useCallback((x: number, y: number, maxRadius: number) => {
    const ring = document.createElement('div');
    ring.className = 'theme-ripple-ring';
    const size = maxRadius * 2;
    ring.style.left = `${x}px`;
    ring.style.top = `${y}px`;
    ring.style.width = `${size}px`;
    ring.style.height = `${size}px`;
    document.body.appendChild(ring);
    window.setTimeout(() => ring.remove(), 660);
  }, []);

  const triggerThemeChange = useCallback(
    (next: RippleTarget, originEvent?: { readonly clientX?: number; readonly clientY?: number; readonly currentTarget?: EventTarget | null }) => {
      const nextMode = next.mode ?? mode;
      const nextPalette = next.palette ?? palette;
      if (nextMode === mode && nextPalette === palette) return;

      let x = window.innerWidth - 120;
      let y = 36;
      if (originEvent?.currentTarget instanceof HTMLElement) {
        const rect = originEvent.currentTarget.getBoundingClientRect();
        x = rect.left + rect.width / 2;
        y = rect.top + rect.height / 2;
      } else if (typeof originEvent?.clientX === 'number' && typeof originEvent?.clientY === 'number') {
        x = originEvent.clientX;
        y = originEvent.clientY;
      }

      const maxRadius = Math.hypot(
        Math.max(x, window.innerWidth - x),
        Math.max(y, window.innerHeight - y),
      );

      const reducedMotion = window.matchMedia?.('(prefers-reduced-motion: reduce)').matches;
      const docWithVt = document as Document & {
        startViewTransition?: (cb: () => void) => ViewTransitionLike;
      };

      const commit = () => {
        flushSync(() => {
          setMode(nextMode);
          setPalette(nextPalette);
        });
        applyDomTheme(nextMode, nextPalette);
      };

      if (reducedMotion || typeof docWithVt.startViewTransition !== 'function') {
        commit();
        spawnRing(x, y, maxRadius);
        return;
      }

      spawnRing(x, y, maxRadius);

      try {
        const transition = docWithVt.startViewTransition(() => {
          commit();
        });
        transition.ready
          .then(() => {
            document.documentElement.animate(
              {
                clipPath: [
                  `circle(0px at ${x}px ${y}px)`,
                  `circle(${maxRadius}px at ${x}px ${y}px)`,
                ],
              },
              {
                duration: 560,
                easing: 'cubic-bezier(0.22, 1, 0.36, 1)',
                pseudoElement: '::view-transition-new(root)',
              },
            );
          })
          .catch(() => {
            // fallback already committed
          });
      } catch {
        commit();
      }
    },
    [mode, palette, spawnRing],
  );

  const toggleMode = useCallback(
    (event?: { readonly clientX?: number; readonly clientY?: number; readonly currentTarget?: EventTarget | null }) => {
      triggerThemeChange({ mode: mode === 'light' ? 'dark' : 'light' }, event);
    },
    [mode, triggerThemeChange],
  );

  const selectPalette = useCallback(
    (
      nextPalette: PaletteKey,
      event?: { readonly clientX?: number; readonly clientY?: number; readonly currentTarget?: EventTarget | null },
    ) => {
      triggerThemeChange({ palette: nextPalette }, event);
    },
    [triggerThemeChange],
  );

  return {
    mode,
    palette,
    toggleMode,
    selectPalette,
    triggerThemeChange,
  };
};
