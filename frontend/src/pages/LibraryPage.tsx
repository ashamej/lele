import React from 'react';
import { Clock, Disc3, FilePlus, FolderPlus, Play, RefreshCw } from 'lucide-react';
import { APP_COPY, formatTotalHours } from '../data/mockData';
import { Playlist, Track } from '../types/music';
import { GenerativeCover } from '../components/GenerativeCover';
import { TrackGridCards } from '../components/TrackGridCards';
import { TrackListTable } from '../components/TrackListTable';

export interface LibraryPageProps {
  readonly tracks: readonly Track[];
  readonly totalDurationSec: number;
  readonly viewMode: 'list' | 'grid';
  readonly loading: boolean;
  readonly currentTrackId: string | null;
  readonly isPlaying: boolean;
  readonly isFavorite: (trackId: string) => boolean;
  readonly userPlaylists: readonly Playlist[];
  readonly onPlayAll: () => void;
  readonly onPlayAt: (index: number) => void;
  readonly onImportFolder: () => void;
  readonly onImportFiles: () => void;
  readonly onRescan: () => void;
  readonly onToggleFavorite: (track: Track) => void;
  readonly onEnqueueNext: (track: Track) => void;
  readonly onAddToPlaylist: (playlistId: string, track: Track) => void;
  readonly onRemoveTrack: (trackId: string) => void;
}

export const LibraryPage: React.FC<LibraryPageProps> = ({
  tracks,
  totalDurationSec,
  viewMode,
  loading,
  currentTrackId,
  isPlaying,
  isFavorite,
  userPlaylists,
  onPlayAll,
  onPlayAt,
  onImportFolder,
  onImportFiles,
  onRescan,
  onToggleFavorite,
  onEnqueueNext,
  onAddToPlaylist,
  onRemoveTrack,
}) => {
  return (
    <div className="space-y-6 pb-32">
      {/* 非对称大色块 Hero 特征卡 */}
      <section className="relative overflow-hidden rounded-[24px] border border-line bg-surface p-6 shadow-card sm:p-7 dark:border-line dark:bg-surface">
        <div className="pointer-events-none absolute -right-12 -top-12 h-40 w-40 rounded-full bg-clash-soft" />
        <div className="relative flex flex-col gap-6 sm:flex-row sm:items-center">
          <div className="h-[132px] w-[132px] shrink-0 overflow-hidden rounded-[22px] border border-line shadow-card sm:h-[148px] sm:w-[148px]">
            <GenerativeCover seed="lele-library-hero" className="h-full w-full" />
          </div>

          <div className="min-w-0 flex-1">
            <span className="inline-flex items-center gap-1.5 rounded-full bg-primary-soft px-3 py-1 text-xs font-bold text-primary dark:bg-primary-soft dark:text-primary">
              <span className="h-1.5 w-1.5 rounded-full bg-clash" />
              本地无损工作台
            </span>
            <h2 className="mt-2.5 font-display text-3xl font-extrabold tracking-tight text-ink dark:text-ink">
              {APP_COPY.localLibraryTitle}
            </h2>
            <p className="mt-2 max-w-[58ch] text-sm leading-relaxed text-muted dark:text-muted">
              {APP_COPY.localLibraryDesc}
            </p>

            <div className="mt-4 flex flex-wrap items-center gap-4 text-xs font-medium text-muted dark:text-muted">
              <span className="inline-flex items-center gap-1.5">
                <Disc3 className="h-4 w-4 text-primary" />
                <span className="tabular-mono font-semibold text-ink dark:text-ink">{tracks.length}</span> 首曲目
              </span>
              <span className="h-3.5 w-px bg-line dark:bg-line" />
              <span className="inline-flex items-center gap-1.5">
                <Clock className="h-4 w-4 text-clash" />
                <span className="tabular-mono font-semibold text-ink dark:text-ink">
                  {formatTotalHours(totalDurationSec)}
                </span>
              </span>
            </div>

            <div className="mt-5 flex flex-wrap items-center gap-2.5">
              <button
                type="button"
                disabled={tracks.length === 0}
                onClick={onPlayAll}
                className="inline-flex items-center gap-2 rounded-control bg-primary px-5 py-2.5 text-sm font-bold text-on-primary shadow-card transition-all duration-200 ease-spring hover:-translate-y-0.5 active:scale-95 disabled:opacity-40"
              >
                <Play className="h-4 w-4 fill-current" />
                播放全部
              </button>
              <button
                type="button"
                onClick={onImportFolder}
                className="inline-flex items-center gap-2 rounded-control border border-line bg-surface px-4 py-2.5 text-sm font-semibold text-ink transition-colors hover:bg-surface-alt active:scale-95 dark:border-line dark:bg-surface dark:text-ink"
              >
                <FolderPlus className="h-4 w-4 text-clash" />
                导入文件夹
              </button>
              <button
                type="button"
                onClick={onImportFiles}
                className="inline-flex items-center gap-2 rounded-control border border-line bg-surface px-4 py-2.5 text-sm font-semibold text-ink transition-colors hover:bg-surface-alt active:scale-95 dark:border-line dark:bg-surface dark:text-ink"
              >
                <FilePlus className="h-4 w-4 text-primary" />
                添加文件
              </button>
              <button
                type="button"
                disabled={loading}
                onClick={onRescan}
                title="重新扫描已添加目录"
                className="inline-flex items-center justify-center rounded-control border border-line bg-surface p-2.5 text-muted transition-colors hover:bg-surface-alt hover:text-ink active:scale-95 dark:border-line dark:bg-surface dark:text-muted"
              >
                <RefreshCw className={`h-4 w-4 ${loading ? 'animate-spin' : ''}`} />
              </button>
            </div>
          </div>
        </div>
      </section>

      {/* 列表或网格 */}
      {viewMode === 'grid' && tracks.length > 0 ? (
        <TrackGridCards
          tracks={tracks}
          currentTrackId={currentTrackId}
          isFavorite={isFavorite}
          onPlayAt={onPlayAt}
          onToggleFavorite={onToggleFavorite}
        />
      ) : (
        <TrackListTable
          tracks={tracks}
          currentTrackId={currentTrackId}
          isPlaying={isPlaying}
          isFavorite={isFavorite}
          userPlaylists={userPlaylists}
          allowDelete
          emptyTitle={APP_COPY.emptyLibraryTitle}
          emptyHint={APP_COPY.emptyLibraryHint}
          onPlayAt={onPlayAt}
          onToggleFavorite={onToggleFavorite}
          onEnqueueNext={onEnqueueNext}
          onAddToPlaylist={onAddToPlaylist}
          onDeleteAt={(_, track) => onRemoveTrack(track.id)}
        />
      )}

      <p className="px-1 text-xs text-muted dark:text-muted">{APP_COPY.shortcutHint}</p>
    </div>
  );
};

export default LibraryPage;
