import React from 'react';
import {
  ChevronLeft,
  ChevronRight,
  FolderPlus,
  Heart,
  KeyRound,
  ListPlus,
  Play,
  Search,
  Sparkles,
  X,
} from 'lucide-react';
import {
  DISCOVER_KEYWORDS,
  ONLINE_PROVIDERS,
  formatDurationMs,
} from '../data/mockData';
import {
  AuthState,
  ProviderKey,
  SearchDrawerMode,
  Track,
} from '../types/music';
import { Artwork } from './Artwork';

export interface SearchModeDrawerProps {
  readonly isOpen: boolean;
  readonly mode: SearchDrawerMode;
  readonly onToggleOpen: () => void;
  readonly onSwitchMode: (mode: SearchDrawerMode) => void;
  // 本地曲库检索
  readonly localQuery: string;
  readonly onLocalQueryChange: (q: string) => void;
  readonly localResults: readonly Track[];
  readonly totalLocalCount: number;
  readonly onImportFolder: () => void;
  // 在线三平台检索
  readonly provider: ProviderKey;
  readonly onSwitchProvider: (provider: ProviderKey) => void;
  readonly onlineQuery: string;
  readonly onOnlineQueryChange: (q: string) => void;
  readonly onOnlineSearch: (kw?: string, targetProvider?: ProviderKey) => void;
  readonly onlineResults: readonly Track[];
  readonly onlineSearching: boolean;
  readonly onlineHasSearched: boolean;
  readonly onlineError: string | null;
  readonly auth: AuthState;
  readonly onOpenAuthModal: (provider: ProviderKey) => void;
  // 公共曲目动作
  readonly currentTrackId: string | null;
  readonly isFavorite: (trackId: string) => boolean;
  readonly onPlayTrack: (track: Track, listContext?: readonly Track[], index?: number) => void;
  readonly onEnqueueNext: (track: Track) => void;
  readonly onToggleFavorite: (track: Track) => void;
}

export const SearchModeDrawer: React.FC<SearchModeDrawerProps> = ({
  isOpen,
  mode,
  onToggleOpen,
  onSwitchMode,
  localQuery,
  onLocalQueryChange,
  localResults,
  totalLocalCount,
  onImportFolder,
  provider,
  onSwitchProvider,
  onlineQuery,
  onOnlineQueryChange,
  onOnlineSearch,
  onlineResults,
  onlineSearching,
  onlineHasSearched,
  onlineError,
  auth,
  onOpenAuthModal,
  currentTrackId,
  isFavorite,
  onPlayTrack,
  onEnqueueNext,
  onToggleFavorite,
}) => {
  const isOnline = mode === 'online';
  const activeProviderLoggedIn = auth[provider];

  return (
    <div
      className={`fixed bottom-0 right-0 top-0 z-40 flex items-center transition-transform duration-500 ease-spring ${
        isOpen ? 'translate-x-0' : 'translate-x-[380px] sm:translate-x-[392px]'
      }`}
    >
      {/* 界面侧面常驻撞色拉手滑块 */}
      <button
        type="button"
        onClick={onToggleOpen}
        aria-expanded={isOpen}
        title={isOpen ? '收起搜索抽屉 (Ctrl+K)' : '展开本地/在线搜索抽屉 (Ctrl+K)'}
        className={`group -mr-px flex flex-col items-center gap-2 rounded-l-2xl border border-r-0 border-line px-2 py-4 shadow-drawer transition-all duration-300 ease-spring active:scale-95 ${
          isOnline
            ? 'bg-clash text-on-clash dark:bg-clash dark:text-on-clash'
            : 'bg-primary text-on-primary dark:bg-primary dark:text-on-primary'
        }`}
      >
        <span className="transition-transform duration-300 ease-spring group-hover:scale-110">
          {isOpen ? <ChevronRight className="h-4 w-4" /> : <ChevronLeft className="h-4 w-4" />}
        </span>
        <span className="writing-vertical text-[11px] font-bold tracking-[0.2em]">
          {isOnline ? '在线搜索' : '本地检索'}
        </span>
        <span className="h-1.5 w-1.5 rounded-full bg-highlight" />
      </button>

      {/* 右侧抽屉主体 */}
      <aside className="flex h-full w-[380px] sm:w-[392px] flex-col border-l border-line bg-surface shadow-drawer dark:border-line dark:bg-surface">
        {/* 顶部双态滑动切换滑块（本地曲库 <-> 在线搜索） */}
        <div className="border-b border-line px-5 pb-4 pt-5 dark:border-line">
          <div className="mb-3 flex items-center justify-between">
            <div className="flex items-center gap-2">
              <Sparkles className={`h-4 w-4 ${isOnline ? 'text-clash' : 'text-primary'}`} />
              <span className="font-display text-sm font-bold tracking-tight text-ink dark:text-ink">
                快捷检索抽屉
              </span>
            </div>
            <button
              type="button"
              onClick={onToggleOpen}
              className="flex h-7 w-7 items-center justify-center rounded-full bg-surface-alt text-muted transition-colors hover:text-ink dark:bg-surface-alt dark:text-muted dark:hover:text-ink"
              aria-label="关闭抽屉"
            >
              <X className="h-4 w-4" />
            </button>
          </div>

          {/* 弹簧双态滑块轨道 */}
          <div
            className="relative grid grid-cols-2 rounded-full border border-line bg-surface-alt p-1 dark:border-line dark:bg-surface-alt"
            role="tablist"
            aria-label="切换本地或在线搜索"
          >
            <div
              className={`pointer-events-none absolute bottom-1 top-1 w-[calc(50%-4px)] rounded-full shadow-card transition-all duration-300 ease-spring ${
                isOnline
                  ? 'translate-x-[calc(100%+4px)] bg-clash dark:bg-clash'
                  : 'translate-x-1 bg-primary dark:bg-primary'
              }`}
            />
            <button
              type="button"
              role="tab"
              aria-selected={!isOnline}
              onClick={() => onSwitchMode('local')}
              className={`relative z-10 rounded-full py-2 text-xs font-bold tracking-wide transition-colors duration-200 ${
                !isOnline ? 'text-on-primary dark:text-on-primary' : 'text-muted hover:text-ink dark:text-muted dark:hover:text-ink'
              }`}
            >
              本地曲库
            </button>
            <button
              type="button"
              role="tab"
              aria-selected={isOnline}
              onClick={() => onSwitchMode('online')}
              className={`relative z-10 rounded-full py-2 text-xs font-bold tracking-wide transition-colors duration-200 ${
                isOnline ? 'text-on-clash dark:text-on-clash' : 'text-muted hover:text-ink dark:text-muted dark:hover:text-ink'
              }`}
            >
              在线搜索
            </button>
          </div>
        </div>

        {/* 双面板横向滑动容器 */}
        <div className="relative flex-1 overflow-hidden">
          <div
            className={`flex h-full w-[200%] transition-transform duration-500 ease-spring ${
              isOnline ? '-translate-x-1/2' : 'translate-x-0'
            }`}
          >
            {/* 面板 A：本地曲库实时检索 */}
            <div className="flex h-full w-1/2 flex-col px-5 py-4">
              <div className="relative mb-3">
                <Search className="pointer-events-none absolute left-3.5 top-1/2 h-4 w-4 -translate-y-1/2 text-muted dark:text-muted" />
                <input
                  type="text"
                  value={localQuery}
                  onChange={(e) => onLocalQueryChange(e.target.value)}
                  placeholder="筛选本地歌名、歌手或专辑…"
                  className="w-full rounded-control border border-line bg-surface-alt py-2.5 pl-10 pr-9 text-sm text-ink placeholder:text-muted focus:border-primary focus:outline-none focus:ring-2 focus:ring-primary/20 dark:border-line dark:bg-surface-alt dark:text-ink dark:placeholder:text-muted"
                />
                {localQuery && (
                  <button
                    type="button"
                    onClick={() => onLocalQueryChange('')}
                    className="absolute right-3 top-1/2 -translate-y-1/2 text-muted hover:text-ink dark:text-muted dark:hover:text-ink"
                    aria-label="清空本地搜索"
                  >
                    <X className="h-4 w-4" />
                  </button>
                )}
              </div>

              <div className="mb-3 flex items-center justify-between text-xs text-muted dark:text-muted">
                <span>
                  {localQuery.trim()
                    ? `匹配 ${localResults.length} 首本地曲目`
                    : `本地共 ${totalLocalCount} 首`}
                </span>
                <button
                  type="button"
                  onClick={onImportFolder}
                  className="inline-flex items-center gap-1 font-semibold text-primary hover:underline dark:text-primary"
                >
                  <FolderPlus className="h-3.5 w-3.5" />
                  导入目录
                </button>
              </div>

              <div className="nice-scroll flex-1 space-y-2 overflow-y-auto pb-24 pr-1">
                {totalLocalCount === 0 ? (
                  <div className="rounded-card border border-dashed border-line bg-surface-alt/60 px-5 py-10 text-center dark:border-line dark:bg-surface-alt/40">
                    <p className="mb-3 text-sm font-semibold text-ink dark:text-ink">本地曲库暂无曲目</p>
                    <button
                      type="button"
                      onClick={onImportFolder}
                      className="inline-flex items-center gap-2 rounded-control bg-primary px-4 py-2 text-xs font-bold text-on-primary transition-transform active:scale-95"
                    >
                      <FolderPlus className="h-3.5 w-3.5" />
                      导入本地音乐文件夹
                    </button>
                  </div>
                ) : localResults.length === 0 ? (
                  <div className="rounded-card bg-surface-alt/50 px-5 py-8 text-center text-sm text-muted dark:bg-surface-alt/30 dark:text-muted">
                    没有找到包含「{localQuery}」的本地歌曲
                  </div>
                ) : (
                  localResults.map((track, idx) => {
                    const active = currentTrackId === track.id;
                    const fav = isFavorite(track.id);
                    return (
                      <div
                        key={track.id}
                        className={`group flex items-center gap-3 rounded-control border p-2.5 transition-all duration-200 hover:-translate-y-0.5 ${
                          active
                            ? 'border-primary/40 bg-primary-soft dark:border-primary/40 dark:bg-primary-soft'
                            : 'border-line bg-canvas/60 hover:bg-surface-alt dark:border-line dark:bg-canvas/40 dark:hover:bg-surface-alt'
                        }`}
                      >
                        <button
                          type="button"
                          onClick={() => onPlayTrack(track, localResults, idx)}
                          className="relative shrink-0"
                        >
                          <Artwork track={track} className="h-11 w-11" roundedClassName="rounded-xl" />
                          <span className="absolute inset-0 flex items-center justify-center rounded-xl bg-ink/40 opacity-0 transition-opacity group-hover:opacity-100">
                            <Play className="h-4 w-4 fill-white text-white" />
                          </span>
                        </button>
                        <div className="min-w-0 flex-1">
                          <div className={`truncate text-sm font-semibold ${active ? 'text-primary dark:text-primary' : 'text-ink dark:text-ink'}`}>
                            {track.title}
                          </div>
                          <div className="truncate text-xs text-muted dark:text-muted">
                            {track.artist || '未知艺术家'} ·{' '}
                            <span className="tabular-mono">{formatDurationMs(track.durationMs)}</span>
                          </div>
                        </div>
                        <div className="flex shrink-0 items-center gap-1">
                          <button
                            type="button"
                            onClick={() => onEnqueueNext(track)}
                            title="下一首播放"
                            className="rounded-lg p-1.5 text-muted hover:bg-surface hover:text-primary dark:text-muted dark:hover:bg-surface dark:hover:text-primary"
                          >
                            <ListPlus className="h-4 w-4" />
                          </button>
                          <button
                            type="button"
                            onClick={() => onToggleFavorite(track)}
                            title={fav ? '取消收藏' : '加入收藏'}
                            className={`rounded-lg p-1.5 transition-colors hover:bg-surface dark:hover:bg-surface ${
                              fav ? 'text-clash dark:text-clash' : 'text-muted hover:text-clash dark:text-muted'
                            }`}
                          >
                            <Heart className={`h-4 w-4 ${fav ? 'fill-current' : ''}`} />
                          </button>
                        </div>
                      </div>
                    );
                  })
                )}
              </div>
            </div>

            {/* 面板 B：在线三平台音源搜索 */}
            <div className="flex h-full w-1/2 flex-col px-5 py-4">
              {/* 平台切换 + 登录管理 */}
              <div className="mb-3 flex items-center justify-between gap-2">
                <div className="flex flex-wrap items-center gap-1.5">
                  {ONLINE_PROVIDERS.map((p) => {
                    const active = provider === p.key;
                    return (
                      <button
                        key={p.key}
                        type="button"
                        onClick={() => onSwitchProvider(p.key)}
                        className={`rounded-full px-3 py-1 text-xs font-semibold transition-all duration-200 ease-spring active:scale-95 ${
                          active
                            ? 'bg-primary text-on-primary shadow-card dark:bg-primary dark:text-on-primary'
                            : 'bg-surface-alt text-muted hover:text-ink dark:bg-surface-alt dark:text-muted dark:hover:text-ink'
                        }`}
                      >
                        {p.shortName}
                      </button>
                    );
                  })}
                </div>
                <button
                  type="button"
                  onClick={() => onOpenAuthModal(provider)}
                  className="inline-flex shrink-0 items-center gap-1.5 rounded-full border border-line bg-surface px-2.5 py-1 text-[11px] font-semibold text-ink transition-colors hover:border-clash hover:text-clash dark:border-line dark:bg-surface dark:text-ink"
                  title="管理平台登录凭证"
                >
                  <span
                    className={`h-2 w-2 rounded-full ${
                      activeProviderLoggedIn ? 'bg-primary' : 'bg-highlight'
                    }`}
                  />
                  <KeyRound className="h-3 w-3" />
                  <span>{activeProviderLoggedIn ? '已就绪' : '登录'}</span>
                </button>
              </div>

              {/* 搜索输入 */}
              <form
                onSubmit={(e) => {
                  e.preventDefault();
                  onOnlineSearch();
                }}
                className="relative mb-3 flex gap-2"
              >
                <div className="relative flex-1">
                  <Search className="pointer-events-none absolute left-3.5 top-1/2 h-4 w-4 -translate-y-1/2 text-muted dark:text-muted" />
                  <input
                    type="text"
                    value={onlineQuery}
                    onChange={(e) => onOnlineQueryChange(e.target.value)}
                    placeholder="搜歌名、歌手，回车检索…"
                    className="w-full rounded-control border border-line bg-surface-alt py-2.5 pl-10 pr-8 text-sm text-ink placeholder:text-muted focus:border-clash focus:outline-none focus:ring-2 focus:ring-clash/20 dark:border-line dark:bg-surface-alt dark:text-ink dark:placeholder:text-muted"
                  />
                  {onlineQuery && (
                    <button
                      type="button"
                      onClick={() => onOnlineQueryChange('')}
                      className="absolute right-2.5 top-1/2 -translate-y-1/2 text-muted hover:text-ink dark:text-muted dark:hover:text-ink"
                    >
                      <X className="h-3.5 w-3.5" />
                    </button>
                  )}
                </div>
                <button
                  type="submit"
                  className="shrink-0 rounded-control bg-clash px-3.5 py-2 text-xs font-bold text-on-clash shadow-card transition-transform active:scale-95 dark:bg-clash dark:text-on-clash"
                >
                  搜索
                </button>
              </form>

              {/* 状态行 */}
              <div className="mb-2.5 flex items-center justify-between text-xs text-muted dark:text-muted">
                <span>搜索结果</span>
                <span className="tabular-mono">{onlineSearching ? '检索中…' : onlineResults.length}</span>
              </div>

              {/* 结果列表 / 骨架屏 / 快捷词 */}
              <div className="nice-scroll flex-1 space-y-2 overflow-y-auto pb-24 pr-1">
                {onlineSearching ? (
                  Array.from({ length: 5 }).map((_, i) => (
                    <div
                      key={i}
                      className="flex animate-pulse items-center gap-3 rounded-control border border-line bg-surface-alt/50 p-2.5 dark:border-line dark:bg-surface-alt/30"
                    >
                      <div className="h-11 w-11 rounded-xl bg-surface-alt dark:bg-surface-alt" />
                      <div className="flex-1 space-y-2">
                        <div className="h-3.5 w-2/3 rounded bg-surface-alt dark:bg-surface-alt" />
                        <div className="h-2.5 w-1/2 rounded bg-surface-alt dark:bg-surface-alt" />
                      </div>
                    </div>
                  ))
                ) : onlineError ? (
                  <div className="rounded-card border border-clash/30 bg-clash-soft px-4 py-4 text-xs leading-relaxed text-ink dark:border-clash/30 dark:bg-clash-soft dark:text-ink">
                    {onlineError}
                  </div>
                ) : !onlineHasSearched ? (
                  <div className="rounded-card border border-dashed border-line bg-surface-alt/50 p-4 dark:border-line dark:bg-surface-alt/30">
                    <div className="mb-2.5 text-xs font-semibold text-muted dark:text-muted">
                      快速试试这些关键词
                    </div>
                    <div className="flex flex-wrap gap-2">
                      {DISCOVER_KEYWORDS.map((item) => (
                        <button
                          key={item.query}
                          type="button"
                          onClick={() => onOnlineSearch(item.query)}
                          className="rounded-full border border-line bg-surface px-3 py-1.5 text-xs font-medium text-ink transition-all hover:border-clash hover:text-clash active:scale-95 dark:border-line dark:bg-surface dark:text-ink"
                        >
                          {item.label}
                        </button>
                      ))}
                    </div>
                  </div>
                ) : onlineResults.length === 0 ? (
                  <div className="rounded-card bg-surface-alt/50 px-5 py-8 text-center text-sm text-muted dark:bg-surface-alt/30 dark:text-muted">
                    未找到相关歌曲，换个关键词或切换平台试试
                  </div>
                ) : (
                  onlineResults.map((track, idx) => {
                    const active = currentTrackId === track.id;
                    const fav = isFavorite(track.id);
                    return (
                      <div
                        key={track.id}
                        className={`group flex items-center gap-3 rounded-control border p-2.5 transition-all duration-200 hover:-translate-y-0.5 ${
                          active
                            ? 'border-clash/40 bg-clash-soft dark:border-clash/40 dark:bg-clash-soft'
                            : 'border-line bg-canvas/60 hover:bg-surface-alt dark:border-line dark:bg-canvas/40 dark:hover:bg-surface-alt'
                        }`}
                      >
                        <button
                          type="button"
                          onClick={() => onPlayTrack(track, onlineResults, idx)}
                          className="relative shrink-0"
                        >
                          <Artwork track={track} className="h-11 w-11" roundedClassName="rounded-xl" />
                          <span className="absolute inset-0 flex items-center justify-center rounded-xl bg-ink/40 opacity-0 transition-opacity group-hover:opacity-100">
                            <Play className="h-4 w-4 fill-white text-white" />
                          </span>
                        </button>
                        <div className="min-w-0 flex-1">
                          <div className={`truncate text-sm font-semibold ${active ? 'text-clash dark:text-clash' : 'text-ink dark:text-ink'}`}>
                            {track.title}
                          </div>
                          <div className="truncate text-xs text-muted dark:text-muted">
                            {track.artist || '未知歌手'}
                            {track.album ? ` · ${track.album}` : ''}
                          </div>
                          <div className="tabular-mono mt-0.5 text-[11px] text-muted dark:text-muted">
                            {formatDurationMs(track.durationMs)}
                          </div>
                        </div>
                        <div className="flex shrink-0 items-center gap-1">
                          <button
                            type="button"
                            onClick={() => onPlayTrack(track, onlineResults, idx)}
                            title="立即试听"
                            className="rounded-lg p-1.5 text-primary hover:bg-surface dark:text-primary dark:hover:bg-surface"
                          >
                            <Play className="h-4 w-4" />
                          </button>
                          <button
                            type="button"
                            onClick={() => onEnqueueNext(track)}
                            title="下一首播放"
                            className="rounded-lg p-1.5 text-muted hover:bg-surface hover:text-ink dark:text-muted dark:hover:bg-surface dark:hover:text-ink"
                          >
                            <ListPlus className="h-4 w-4" />
                          </button>
                          <button
                            type="button"
                            onClick={() => onToggleFavorite(track)}
                            title={fav ? '取消收藏' : '收藏到我喜欢'}
                            className={`rounded-lg p-1.5 transition-colors hover:bg-surface dark:hover:bg-surface ${
                              fav ? 'text-clash dark:text-clash' : 'text-muted hover:text-clash dark:text-muted'
                            }`}
                          >
                            <Heart className={`h-4 w-4 ${fav ? 'fill-current' : ''}`} />
                          </button>
                        </div>
                      </div>
                    );
                  })
                )}
              </div>
            </div>
          </div>
        </div>
      </aside>
    </div>
  );
};

export default SearchModeDrawer;
