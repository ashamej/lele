import React from 'react';
import {
  Heart,
  ListMusic,
  Loader2,
  Mic2,
  Pause,
  Play,
  Repeat,
  Repeat1,
  Shuffle,
  SkipBack,
  SkipForward,
  Volume2,
  VolumeX,
} from 'lucide-react';
import { PLAY_MODE_LABELS, formatDurationMs } from '../data/mockData';
import { PlayMode, Track } from '../types/music';
import { Artwork } from './Artwork';

export interface PlayerDockBarProps {
  readonly currentTrack: Track | null;
  readonly isPlaying: boolean;
  readonly loadingTrack: boolean;
  readonly positionMs: number;
  readonly durationMs: number;
  readonly volume: number;
  readonly muted: boolean;
  readonly playMode: PlayMode;
  readonly isFavorite: boolean;
  readonly drawerOpen: boolean;
  readonly onTogglePlayPause: () => void;
  readonly onPrevious: () => void;
  readonly onNext: () => void;
  readonly onSeek: (ms: number) => void;
  readonly onSetVolume: (v: number) => void;
  readonly onToggleMute: () => void;
  readonly onCyclePlayMode: () => void;
  readonly onToggleFavorite: () => void;
  readonly onOpenNowPlaying: () => void;
  readonly onOpenQueue: () => void;
}

export const PlayerDockBar: React.FC<PlayerDockBarProps> = ({
  currentTrack,
  isPlaying,
  loadingTrack,
  positionMs,
  durationMs,
  volume,
  muted,
  playMode,
  isFavorite,
  drawerOpen,
  onTogglePlayPause,
  onPrevious,
  onNext,
  onSeek,
  onSetVolume,
  onToggleMute,
  onCyclePlayMode,
  onToggleFavorite,
  onOpenNowPlaying,
  onOpenQueue,
}) => {
  const safeDuration = durationMs > 0 ? durationMs : 1;
  const progressPercent = Math.min(100, Math.max(0, (positionMs / safeDuration) * 100));

  const renderModeIcon = () => {
    if (playMode === 'repeatOne') return <Repeat1 className="h-4 w-4 text-primary" />;
    if (playMode === 'shuffle') return <Shuffle className="h-4 w-4 text-clash" />;
    return <Repeat className={`h-4 w-4 ${playMode === 'loopAll' ? 'text-primary' : 'text-muted'}`} />;
  };

  return (
    <div
      className={`pointer-events-none fixed bottom-4 left-4 right-4 z-30 flex justify-center transition-all duration-500 ease-spring ${
        drawerOpen ? 'md:left-[256px] xl:right-[416px]' : 'md:left-[256px] md:right-14'
      }`}
    >
      <footer className="pointer-events-auto flex w-full max-w-[1160px] flex-wrap items-center justify-between gap-4 rounded-card border border-line bg-surface/95 px-5 py-3 shadow-dock backdrop-blur-xl dark:border-line dark:bg-surface/95">
        {/* 左侧曲目信息 */}
        <div className="flex min-w-0 flex-1 items-center gap-3 sm:max-w-[260px]">
          <button
            type="button"
            onClick={onOpenNowPlaying}
            className="group relative shrink-0 transition-transform duration-200 ease-spring hover:scale-105 active:scale-95"
            title="展开沉浸歌词页"
          >
            <Artwork track={currentTrack} className="h-12 w-12" roundedClassName="rounded-xl" />
          </button>
          <div className="min-w-0 flex-1">
            <button
              type="button"
              onClick={onOpenNowPlaying}
              className="block max-w-full truncate text-left text-sm font-bold text-ink hover:text-primary dark:text-ink dark:hover:text-primary"
            >
              {currentTrack ? currentTrack.title : '等待播放曲目'}
            </button>
            <div className="truncate text-xs text-muted dark:text-muted">
              {currentTrack ? currentTrack.artist || '未知艺术家' : '从曲库或右侧搜索抽屉选择歌曲'}
            </div>
          </div>
          {currentTrack && (
            <button
              type="button"
              onClick={onToggleFavorite}
              className={`shrink-0 rounded-full p-2 transition-all active:scale-90 ${
                isFavorite ? 'text-clash dark:text-clash' : 'text-muted hover:text-clash dark:text-muted'
              }`}
              title={isFavorite ? '取消收藏' : '加入我喜欢的音乐'}
            >
              <Heart className={`h-4 w-4 ${isFavorite ? 'fill-current' : ''}`} />
            </button>
          )}
        </div>

        {/* 中央控制与进度条 */}
        <div className="flex w-full flex-col items-center gap-1.5 sm:w-auto sm:flex-[1.5]">
          <div className="flex items-center gap-3">
            <button
              type="button"
              onClick={onCyclePlayMode}
              title={`播放模式：${PLAY_MODE_LABELS[playMode]}`}
              className="rounded-full p-1.5 hover:bg-surface-alt dark:hover:bg-surface-alt"
            >
              {renderModeIcon()}
            </button>
            <button
              type="button"
              onClick={onPrevious}
              title="上一曲"
              className="rounded-full p-1.5 text-ink transition-colors hover:bg-surface-alt hover:text-primary dark:text-ink dark:hover:bg-surface-alt"
            >
              <SkipBack className="h-4 w-4 fill-current" />
            </button>
            <button
              type="button"
              onClick={onTogglePlayPause}
              title={isPlaying ? '暂停 (Space)' : '播放 (Space)'}
              className="flex h-11 w-11 items-center justify-center rounded-full bg-primary text-on-primary shadow-card transition-all duration-200 ease-spring hover:scale-105 active:scale-95 dark:bg-primary dark:text-on-primary"
            >
              {loadingTrack ? (
                <Loader2 className="h-5 w-5 animate-spin" />
              ) : isPlaying ? (
                <Pause className="h-5 w-5 fill-current" />
              ) : (
                <Play className="ml-0.5 h-5 w-5 fill-current" />
              )}
            </button>
            <button
              type="button"
              onClick={onNext}
              title="下一曲"
              className="rounded-full p-1.5 text-ink transition-colors hover:bg-surface-alt hover:text-primary dark:text-ink dark:hover:bg-surface-alt"
            >
              <SkipForward className="h-4 w-4 fill-current" />
            </button>
            <button
              type="button"
              onClick={onOpenNowPlaying}
              title="打开同步歌词"
              className="rounded-full p-1.5 text-muted transition-colors hover:bg-surface-alt hover:text-primary dark:text-muted dark:hover:bg-surface-alt dark:hover:text-primary"
            >
              <Mic2 className="h-4 w-4" />
            </button>
          </div>

          <div className="flex w-full max-w-[460px] items-center gap-2.5">
            <span className="tabular-mono w-11 text-right text-[11px] text-muted dark:text-muted">
              {formatDurationMs(positionMs)}
            </span>
            <div className="relative flex flex-1 items-center">
              <div className="pointer-events-none h-1 w-full overflow-hidden rounded-full bg-surface-alt dark:bg-surface-alt">
                <div
                  className="h-full rounded-full bg-primary transition-[width] duration-100"
                  style={{ width: `${progressPercent}%` }}
                />
              </div>
              <input
                type="range"
                min={0}
                max={safeDuration}
                step={500}
                value={Math.min(positionMs, safeDuration)}
                onChange={(e) => onSeek(Number(e.target.value))}
                aria-label="播放进度"
                className="lele-range absolute inset-0 h-5 w-full opacity-0 hover:opacity-100"
              />
            </div>
            <span className="tabular-mono w-11 text-[11px] text-muted dark:text-muted">
              {formatDurationMs(durationMs)}
            </span>
          </div>
        </div>

        {/* 右侧队列与音量 */}
        <div className="hidden lg:flex items-center gap-3">
          <button
            type="button"
            onClick={onOpenQueue}
            title="播放队列"
            className="rounded-full p-2 text-muted transition-colors hover:bg-surface-alt hover:text-primary dark:text-muted dark:hover:bg-surface-alt dark:hover:text-primary"
          >
            <ListMusic className="h-4 w-4" />
          </button>
          <button
            type="button"
            onClick={onToggleMute}
            title={muted ? '取消静音' : '静音'}
            className="rounded-full p-2 text-muted transition-colors hover:bg-surface-alt hover:text-ink dark:text-muted dark:hover:bg-surface-alt dark:hover:text-ink"
          >
            {muted || volume <= 0 ? <VolumeX className="h-4 w-4 text-clash" /> : <Volume2 className="h-4 w-4" />}
          </button>
          <input
            type="range"
            min={0}
            max={1}
            step={0.02}
            value={muted ? 0 : volume}
            onChange={(e) => onSetVolume(Number(e.target.value))}
            aria-label="音量"
            className="lele-range w-24"
          />
        </div>
      </footer>
    </div>
  );
};

export default PlayerDockBar;
