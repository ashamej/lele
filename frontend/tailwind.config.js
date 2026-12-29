/** @type {import('tailwindcss').Config} */
export default {
  darkMode: 'class',
  content: ['./index.html', './src/**/*.{ts,tsx}'],
  theme: {
    extend: {
      colors: {
        canvas: 'var(--bg-canvas)',
        surface: 'var(--bg-surface)',
        'surface-alt': 'var(--bg-surface-alt)',
        ink: 'var(--ink-primary)',
        muted: 'var(--ink-muted)',
        primary: 'var(--accent-primary)',
        'primary-soft': 'var(--accent-primary-soft)',
        'on-primary': 'var(--ink-on-primary)',
        clash: 'var(--accent-clash)',
        'clash-soft': 'var(--accent-clash-soft)',
        'on-clash': 'var(--ink-on-clash)',
        highlight: 'var(--accent-highlight)',
        line: 'var(--border-subtle)',
      },
      fontFamily: {
        display: ['Outfit', 'Noto Sans SC', 'sans-serif'],
        body: ['Plus Jakarta Sans', 'Noto Sans SC', 'sans-serif'],
        mono: ['JetBrains Mono', 'monospace'],
      },
      borderRadius: {
        card: '20px',
        control: '14px',
      },
      boxShadow: {
        card: 'var(--shadow-card)',
        dock: 'var(--shadow-dock)',
        drawer: 'var(--shadow-drawer)',
      },
      transitionTimingFunction: {
        spring: 'cubic-bezier(0.22, 1, 0.36, 1)',
      },
    },
  },
  plugins: [],
};
