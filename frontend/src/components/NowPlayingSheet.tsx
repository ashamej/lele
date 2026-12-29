import React, { useEffect, useMemo, useRef } from 'react';
import {
  ChevronDown,
  Heart,
  Moon,
  Play,
  Sun,
  Trash2,
} from 'lucide-react';
import {
  PALETTE_OPTIONS,
  formatDurationMs,
  sourceBadgeLabel,
} from '../data/mockData';
import { LyricLine, PaletteKey, ThemeMode, Track } from '../types/music';
import { Artwork } from './Artwork';

export interface NowPlayingSheetProps {
  readonly isOpen: boolean;
  readonly activeTab: 'lyrics' | 'queue';
  readonly onChangeTab: (tab: 'lyrics' | 'queue') => void;
  readonly onClose: () => void;
  readonly currentTrack: Track | null;
  readonly isPlaying: boolean;
  readonly positionMs: number;
  readonly lyrics: readonly LyricLine[];
  readonly lyricHint: string;
  readonly queue: readonly Track[];
  readonly queueIndex: number;
  readonly isFavorite: boolean;
  readonly palette: PaletteKey;
  readonly mode: ThemeMode;
  readonly onSelectPalette: (palette: PaletteKey, e: React.MouseEvent<HTMLButtonElement>) => void;
  readonly onToggleMode: (e: React.MouseEvent<HTMLButtonElement>) => void;
  readonly onToggleFavorite: () => void;
  readonly onSeek: (ms: number) => void;
  readonly onPlayQueueIndex: (index: number) => void;
  readonly onRemoveFromQueue: (index: number) => void;
  readonly onClearQueue: () => void;
}

export const NowPlayingSheet: React.FC<NowPlayingSheetProps> = ({
  isOpen,
  activeTab,
  onChangeTab,
  onClose,
  currentTrack,
  isPlaying,
  positionMs,
  lyrics,
  lyricHint,
  queue,
  queueIndex,
  isFavorite,
  palette,
  mode,
  onSelectPalette,
  onToggleMode,
  onToggleFavorite,
  onSeek,
  onPlayQueueIndex,
  onRemoveFromQueue,
  onClearQueue,
}) => {
  const activeLineRef = useRef<HTMLButtonElement | null>(null);

  const activeLyricIndex = useMemo(() => {
    if (!lyrics.length) return -1;
    let found = -1;
    for (let i = 0; i < lyrics.length; i++) {
      if (positionMs >= lyrics[i].timeMs) {
        found = i;
      } else {
        break;
      }
    }
    return found;
  }, [lyrics, positionMs]);

  useEffect(() => {
    if (isOpen && activeTab === 'lyrics' && activeLineRef.current) {
      activeLineRef.current.scrollIntoView({ block: 'center', behavior: 'smooth' });
    }
  }, [activeLyricIndex, activeTab, isOpen]);

  return (
    <div
      className={`fixed inset-0 z-50 flex flex-col bg-canvas transition-all duration-500 ease-spring dark:bg-canvas ${
        isOpen ? 'pointer-events-auto translate-y-0 opacity-100' : 'pointer-events-none translate-y-full opacity-0'
      }`}
      aria-hidden={!isOpen}
    >
      {/* 顶部简洁栏 */}
      <header className="flex h-[70px] shrink-0 items-center justify-between border-b border-line px-6 dark:border-line">
        <div className="flex items-center gap-3">
          <button
            type="button"
            onClick={onClose}
            className="flex h-10 w-10 items-center justify-center rounded-full border border-line bg-surface text-ink shadow-card transition-transform hover:scale-105 active:scale-95 dark:border-line dark:bg-surface dark:text-ink"
            aria-label="收起沉浸播放页"
          >
            <ChevronDown className="h-5 w-5" />
          </button>
          <span className="inline-flex items-center gap-2 rounded-full bg-surface px-3.5 py-1.5 text-xs font-bold text-ink border border-line dark:border-line dark:bg-surface dark:text-ink">
            <span className={`h-2 w-2 rounded-full ${isPlaying ? 'bg-primary animate-pulse' : 'bg-muted'}`} />
            正在播放
          </span>
        </div>

        <div className="flex items-center gap-3">
          <div className="flex items-center gap-1.5 rounded-full border border-line bg-surface px-2 py-1.5 dark:border-line dark:bg-surface">
            {PALETTE_OPTIONS.map((opt) => {
              const active = palette === opt.key;
              const c1 = mode === 'dark' ? opt.darkPrimary : opt.lightPrimary;
              const c2 = mode === 'dark' ? opt.darkClash : opt.lightClash;
              return (
                <button
                  key={opt.key}
                  type="button"
                  onClick={(e) => onSelectPalette(opt.key, e)}
                  title={`切换至「${opt.name}」`}
                  className={`h-6 w-6 rounded-full transition-transform hover:scale-110 active:scale-95 ${
                    active ? 'ring-2 ring-ink ring-offset-2 ring-offset-surface dark:ring-ink dark:ring-offset-surface' : 'opacity-75 hover:opacity-100'
                  }`}
                  style={{ background: `linear-gradient(135deg, ${c1} 50%, ${c2} 50%)` }}
                />
              );
            })}
          </div>
          <button
            type="button"
            onClick={onToggleMode}
            className="flex h-10 w-10 items-center justify-center rounded-full border border-line bg-surface text-ink shadow-card transition-all hover:border-clash hover:text-clash active:scale-90 dark:border-line dark:bg-surface dark:text-ink"
            title="切换深浅主题（波纹扩散）"
          >
            {mode === 'light' ? <Moon className="h-[18px] w-[18px]" /> : <Sun className="h-[18px] w-[18px]" />}
          </button>
        </div>
      </header>

      {/* 双栏非对称舞台 */}
      <div className="mx-auto grid w-full max-w-[1280px] flex-1 grid-cols-1 gap-8 overflow-hidden px-6 py-8 lg:grid-cols-12">
        {/* 左舞台：撞色封面框 + 黑胶圆盘露角 */}
        <div className="flex flex-col items-center justify-center lg:col-span-5">
          <div className="relative w-full max-w-[380px] rounded-[28px] border border-line bg-surface p-6 shadow-card dark:border-line dark:bg-surface">
            {/* 顶部撞色几何装饰 */}
            <div className="absolute right-6 top-5 h-10 w-10 rounded-full bg-highlight" />
            <div className="absolute left-5 top-5 h-4 w-4 rounded-md bg-clash" />

            <div className="relative mx-auto my-4 flex w-fit items-center justify-center">
              {/* 露出一角的黑胶圆盘 */}
              <div
                className={`animate-vinyl absolute -right-9 h-[210px] w-[210px] rounded-full border-4 border-surface shadow-card dark:border-surface ${
                  isPlaying ? '' : 'vinyl-paused'
                }`}
                style={{
                  background:
                    'radial-gradient(circle at center, var(--accent-clash) 0 14%, var(--bg-surface) 14% 16%, var(--vinyl-color) 16% 100%)',
                }}
              />
              <Artwork
                track={currentTrack}
                className="relative z-10 h-[230px] w-[230px] sm:h-[260px] sm:w-[260px] shadow-dock"
                roundedClassName="rounded-[24px]"
              />
            </div>

            <div className="mt-6 flex items-end justify-between gap-3">
              <div className="min-w-0">
                {currentTrack && (
                  <span className="mb-2 inline-flex rounded-full bg-primary-soft px-2.5 py-0.5 text-[11px] font-bold text-primary dark:bg-primary-soft dark:text-primary">
                    {currentTrack.sourceType === 'local'
                      ? `本地 · ${sourceBadgeLabel('local', '', currentTrack.filePath)}`
                      : `在线 · ${sourceBadgeLabel('online', currentTrack.providerKey, '')}`}
                  </span>
                )}
                <h2 className="truncate font-display text-2xl font-bold tracking-tight text-ink dark:text-ink">
                  {currentTrack ? currentTrack.title : '尚未播放歌曲'}
                </h2>
                <p className="mt-1 truncate text-sm text-muted dark:text-muted">
                  {currentTrack
                    ? `${currentTrack.artist || '未知艺术家'}${currentTrack.album ? ` · ${currentTrack.album}` : ''}`
                    : '选择一首曲目开启沉浸聆听'}
                </p>
              </div>
              {currentTrack && (
                <button
                  type="button"
                  onClick={onToggleFavorite}
                  className={`flex h-11 w-11 shrink-0 items-center justify-center rounded-2xl border border-line bg-surface-alt transition-all active:scale-90 dark:border-line dark:bg-surface-alt ${
                    isFavorite ? 'text-clash dark:text-clash' : 'text-muted hover:text-clash dark:text-muted'
                  }`}
                >
                  <Heart className={`h-5 w-5 ${isFavorite ? 'fill-current' : ''}`} />
                </button>
              )}
            </div>
          </div>
        </div>

        {/* 右舞台：同步歌词 / 播放队列滑动 Tab */}
        <div className="flex min-h-0 flex-col lg:col-span-7">
          <div className="mb-5 flex flex-wrap items-center justify-between gap-3">
            <div className="relative grid w-[220px] grid-cols-2 rounded-full border border-line bg-surface p-1 dark:border-line dark:bg-surface">
              <div
                className={`pointer-events-none absolute bottom-1 top-1 w-[calc(50%-4px)] rounded-full bg-primary transition-transform duration-300 ease-spring ${
                  activeTab === 'queue' ? 'translate-x-[calc(100%+4px)]' : 'translate-x-1'
                }`}
              />
              <button
                type="button"
                onClick={() => onChangeTab('lyrics')}
                className={`relative z-10 rounded-full py-1.5 text-xs font-bold transition-colors ${
                  activeTab === 'lyrics' ? 'text-on-primary' : 'text-muted hover:text-ink dark:text-muted dark:hover:text-ink'
                }`}
              >
                同步歌词
              </button>
              <button
                type="button"
                onClick={() => onChangeTab('queue')}
                className={`relative z-10 rounded-full py-1.5 text-xs font-bold transition-colors ${
                  activeTab === 'queue' ? 'text-on-primary' : 'text-muted hover:text-ink dark:text-muted dark:hover:text-ink'
                }`}
              >
                播放队列 ({queue.length})
              </button>
            </div>

            {activeTab === 'lyrics' ? (
              <span className="text-xs text-muted dark:text-muted">点击任意歌词行跳转对应时间点</span>
            ) : (
              queue.length > 0 && (
                <button
                  type="button"
                  onClick={onClearQueue}
                  className="inline-flex items-center gap-1.5 rounded-full border border-line bg-surface px-3 py-1.5 text-xs font-semibold text-muted hover:border-clash hover:text-clash dark:border-line dark:bg-surface dark:text-muted"
                >
                  <Trash2 className="h-3.5 w-3.5" />
                  清空队列
                </button>
              )
            )}
          </div>

          {/* 歌词 / 队列内容区 */}
          <div className="nice-scroll flex-1 overflow-y-auto pr-2">
            {activeTab === 'lyrics' ? (
              lyrics.length === 0 ? (
                <div className="flex h-full items-center justify-center rounded-card border border-dashed border-line bg-surface/60 px-6 py-16 text-center text-sm text-muted dark:border-line dark:bg-surface/40 dark:text-muted">
                  {lyricHint || '暂无同步歌词'}
                </div>
              ) : (
                <div className="space-y-4 py-12">
                  {lyrics.map((line, i) => {
                    const isActive = i === activeLyricIndex;
                    return (
                      <button
                        key={`${line.timeMs}-${i}`}
                        ref={isActive ? activeLineRef : null}
                        type="button"
                        onClick={() => onSeek(line.timeMs)}
                        className={`flex w-full items-center gap-3.5 rounded-xl px-3 py-1.5 text-left transition-all duration-300 ease-spring hover:bg-surface-alt/60 dark:hover:bg-surface-alt/50 ${
                          isActive
                            ? 'scale-[1.01] text-2xl font-bold text-ink dark:text-ink'
                            : 'text-base font-medium text-muted/75 hover:text-ink dark:text-muted/70 dark:hover:text-ink'
                        }`}
                      >
                        <span
                          className={`h-2.5 w-2.5 shrink-0 rounded-full transition-all duration-300 ${
                            isActive ? 'scale-100 bg-primary' : 'scale-0 bg-transparent'
                          }`}
                        />
                        <span>{line.text}</span>
                      </button>
                    );
                  })}
                </div>
              )
            ) : queue.length === 0 ? (
              <div className="flex h-full items-center justify-center rounded-card border border-dashed border-line bg-surface/60 px-6 py-16 text-sm text-muted dark:border-line dark:bg-surface/40 dark:text-muted">
                当前播放队列为空
              </div>
            ) : (
              <div className="space-y-2 pb-12">
                {queue.map((track, idx) => {
                  const active = idx === queueIndex;
                  return (
                    <div
                      key={`${track.id}-${idx}`}
                      className={`flex items-center gap-3 rounded-control border p-3 transition-colors ${
                        active
                          ? 'border-primary/40 bg-primary-soft dark:border-primary/40 dark:bg-primary-soft'
                          : 'border-line bg-surface hover:bg-surface-alt/70 dark:border-line dark:bg-surface dark:hover:bg-surface-alt/60'
                      }`}
                    >
                      <button
                        type="button"
                        onClick={() => onPlayQueueIndex(idx)}
                        className="relative shrink-0"
                      >
                        <Artwork track={track} className="h-11 w-11" roundedClassName="rounded-xl" />
                        {!active && (
                          <span className="absolute inset-0 flex items-center justify-center rounded-xl bg-ink/35 opacity-0 hover:opacity-100">
                            <Play className="h-4 w-4 fill-white text-white" />
                          </span>
                        )}
                      </button>
                      <div className="min-w-0 flex-1 cursor-pointer" onClick={() => onPlayQueueIndex(idx)}>
                        <div className={`truncate text-sm font-semibold ${active ? 'text-primary dark:text-primary' : 'text-ink dark:text-ink'}`}>
                          {track.title}
                        </div>
                        <div className="truncate text-xs text-muted dark:text-muted">
                          {track.artist || '未知艺术家'}
                        </div>
                      </div>
                      <span className="tabular-mono text-xs text-muted dark:text-muted">
                        {formatDurationMs(track.durationMs)}
                      </span>
                      <button
                        type="button"
                        onClick={() => onRemoveFromQueue(idx)}
                        className="rounded-lg p-1.5 text-muted hover:bg-clash-soft hover:text-clash dark:text-muted"
                        title="移出队列"
                      >
                        <Trash2 className="h-4 w-4" />
                      </button>
                    </div>
                  );
                })}
              </div>
            )}
          </div>
        </div>
      </div>
    </div>
  );
};

export default NowPlayingSheet;
