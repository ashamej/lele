import React from 'react';
import { LayoutGrid, List, Moon, Search, Sun } from 'lucide-react';
import { PALETTE_OPTIONS } from '../data/mockData';
import { PaletteKey, ThemeMode } from '../types/music';

export interface TopHeaderBarProps {
  readonly title: string;
  readonly badgeCount?: number;
  readonly showViewToggle?: boolean;
  readonly viewMode?: 'list' | 'grid';
  readonly onChangeViewMode?: (mode: 'list' | 'grid') => void;
  readonly palette: PaletteKey;
  readonly mode: ThemeMode;
  readonly onSelectPalette: (palette: PaletteKey, event: React.MouseEvent<HTMLButtonElement>) => void;
  readonly onToggleMode: (event: React.MouseEvent<HTMLButtonElement>) => void;
  readonly drawerOpen: boolean;
  readonly onToggleDrawer: () => void;
}

export const TopHeaderBar: React.FC<TopHeaderBarProps> = ({
  title,
  badgeCount,
  showViewToggle = false,
  viewMode = 'list',
  onChangeViewMode,
  palette,
  mode,
  onSelectPalette,
  onToggleMode,
  drawerOpen,
  onToggleDrawer,
}) => {
  return (
    <header className="flex h-[70px] shrink-0 items-center justify-between gap-4 border-b border-line bg-canvas/85 px-6 backdrop-blur-md dark:border-line dark:bg-canvas/85">
      {/* 左侧标题 */}
      <div className="flex min-w-0 items-center gap-3">
        <h1 className="truncate font-display text-2xl font-bold tracking-tight text-ink dark:text-ink">
          {title}
        </h1>
        {typeof badgeCount === 'number' && (
          <span className="tabular-mono rounded-full bg-primary-soft px-2.5 py-0.5 text-xs font-semibold text-primary dark:bg-primary-soft dark:text-primary">
            {badgeCount}
          </span>
        )}
      </div>

      {/* 右侧控制区 */}
      <div className="flex shrink-0 items-center gap-3">
        {showViewToggle && onChangeViewMode && (
          <div className="hidden sm:flex items-center rounded-control border border-line bg-surface p-1 dark:border-line dark:bg-surface">
            <button
              type="button"
              onClick={() => onChangeViewMode('list')}
              title="列表视图"
              className={`rounded-lg p-1.5 transition-all duration-200 ${
                viewMode === 'list'
                  ? 'bg-primary-soft text-primary dark:bg-primary-soft dark:text-primary'
                  : 'text-muted hover:text-ink dark:text-muted dark:hover:text-ink'
              }`}
            >
              <List className="h-4 w-4" />
            </button>
            <button
              type="button"
              onClick={() => onChangeViewMode('grid')}
              title="封面网格视图"
              className={`rounded-lg p-1.5 transition-all duration-200 ${
                viewMode === 'grid'
                  ? 'bg-primary-soft text-primary dark:bg-primary-soft dark:text-primary'
                  : 'text-muted hover:text-ink dark:text-muted dark:hover:text-ink'
              }`}
            >
              <LayoutGrid className="h-4 w-4" />
            </button>
          </div>
        )}

        {/* 三套清新撞色主题圆点快切（均带圆形波纹动画） */}
        <div
          className="flex items-center gap-1.5 rounded-full border border-line bg-surface px-2 py-1.5 dark:border-line dark:bg-surface"
          role="group"
          aria-label="切换撞色主题"
        >
          {PALETTE_OPTIONS.map((opt) => {
            const active = palette === opt.key;
            const c1 = mode === 'dark' ? opt.darkPrimary : opt.lightPrimary;
            const c2 = mode === 'dark' ? opt.darkClash : opt.lightClash;
            return (
              <button
                key={opt.key}
                type="button"
                title={`切换至「${opt.name}」`}
                onClick={(e) => onSelectPalette(opt.key, e)}
                className={`relative h-6 w-6 rounded-full transition-all duration-200 ease-spring hover:scale-110 active:scale-95 ${
                  active ? 'ring-2 ring-ink ring-offset-2 ring-offset-surface dark:ring-ink dark:ring-offset-surface' : 'opacity-75 hover:opacity-100'
                }`}
                style={{
                  background: `linear-gradient(135deg, ${c1} 50%, ${c2} 50%)`,
                }}
                aria-pressed={active}
                aria-label={opt.name}
              />
            );
          })}
        </div>

        {/* 由点到面圆形波纹深浅主题快切按钮 */}
        <button
          type="button"
          onClick={onToggleMode}
          title={mode === 'light' ? '切换深色模式（波纹扩散）' : '切换浅色模式（波纹扩散）'}
          className="flex h-10 w-10 items-center justify-center rounded-full border border-line bg-surface text-ink shadow-card transition-all duration-300 ease-spring hover:-translate-y-0.5 hover:border-clash hover:text-clash active:scale-90 dark:border-line dark:bg-surface dark:text-ink dark:hover:border-clash dark:hover:text-clash"
          aria-label="切换深浅主题"
        >
          {mode === 'light' ? (
            <Moon className="h-[18px] w-[18px] transition-transform duration-300" />
          ) : (
            <Sun className="h-[18px] w-[18px] transition-transform duration-300" />
          )}
        </button>

        {/* 搜索抽屉开关胶囊 */}
        <button
          type="button"
          onClick={onToggleDrawer}
          className={`flex h-10 items-center gap-2 rounded-full border px-4 text-sm font-semibold transition-all duration-200 ease-spring active:scale-95 ${
            drawerOpen
              ? 'border-clash bg-clash text-on-clash shadow-card dark:border-clash dark:bg-clash dark:text-on-clash'
              : 'border-line bg-surface text-ink hover:border-primary hover:text-primary dark:border-line dark:bg-surface dark:text-ink dark:hover:border-primary dark:hover:text-primary'
          }`}
          title="展开或收起右侧搜索抽屉 (Ctrl+K)"
        >
          <Search className="h-4 w-4" />
          <span className="hidden sm:inline">搜索</span>
        </button>
      </div>
    </header>
  );
};

export default TopHeaderBar;
