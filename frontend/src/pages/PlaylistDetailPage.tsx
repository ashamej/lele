import React from 'react';
import { Clock, Edit3, Play, Trash2 } from 'lucide-react';
import { formatTotalHours } from '../data/mockData';
import { Playlist, Track } from '../types/music';
import { TrackListTable } from '../components/TrackListTable';

export interface PlaylistDetailPageProps {
  readonly playlist: Playlist;
  readonly userPlaylists: readonly Playlist[];
  readonly currentTrackId: string | null;
  readonly isPlaying: boolean;
  readonly isFavorite: (trackId: string) => boolean;
  readonly onPlayAll: () => void;
  readonly onPlayAt: (index: number) => void;
  readonly onToggleFavorite: (track: Track) => void;
  readonly onEnqueueNext: (track: Track) => void;
  readonly onAddToPlaylist: (playlistId: string, track: Track) => void;
  readonly onMoveTrack: (fromIndex: number, toIndex: number) => void;
  readonly onRemoveTrackAt: (index: number) => void;
  readonly onEditPlaylist: () => void;
  readonly onDeletePlaylist: () => void;
}

export const PlaylistDetailPage: React.FC<PlaylistDetailPageProps> = ({
  playlist,
  userPlaylists,
  currentTrackId,
  isPlaying,
  isFavorite,
  onPlayAll,
  onPlayAt,
  onToggleFavorite,
  onEnqueueNext,
  onAddToPlaylist,
  onMoveTrack,
  onRemoveTrackAt,
  onEditPlaylist,
  onDeletePlaylist,
}) => {
  return (
    <div className="space-y-6 pb-32">
      <section className="relative overflow-hidden rounded-[24px] border border-line bg-surface p-6 shadow-card sm:p-7 dark:border-line dark:bg-surface">
        <div className="flex flex-col gap-6 sm:flex-row sm:items-center">
          <div
            className="flex h-[128px] w-[128px] shrink-0 items-end justify-end rounded-[22px] p-4 shadow-card"
            style={{ backgroundColor: playlist.accentColorHex || 'var(--accent-primary)' }}
          >
            <span className="tabular-mono rounded-full bg-surface/90 px-2.5 py-0.5 text-xs font-bold text-ink">
              {playlist.tracks.length}
            </span>
          </div>

          <div className="min-w-0 flex-1">
            <span className="inline-flex rounded-full bg-surface-alt px-3 py-1 text-[11px] font-bold text-muted dark:bg-surface-alt dark:text-muted">
              {playlist.isSystem ? '系统精选歌单' : '自定义撞色歌单'}
            </span>
            <h2 className="mt-2 font-display text-3xl font-extrabold tracking-tight text-ink dark:text-ink">
              {playlist.name}
            </h2>
            {playlist.description && (
              <p className="mt-1.5 max-w-xl text-sm text-muted dark:text-muted">{playlist.description}</p>
            )}
            <div className="mt-3 flex items-center gap-3 text-xs text-muted dark:text-muted">
              <span className="tabular-mono">{playlist.tracks.length} 首曲目</span>
              <span className="h-3.5 w-px bg-line dark:bg-line" />
              <span className="inline-flex items-center gap-1">
                <Clock className="h-3.5 w-3.5" />
                <span className="tabular-mono">{formatTotalHours(playlist.totalDurationSec)}</span>
              </span>
            </div>

            <div className="mt-5 flex flex-wrap items-center gap-2.5">
              <button
                type="button"
                disabled={playlist.tracks.length === 0}
                onClick={onPlayAll}
                className="inline-flex items-center gap-2 rounded-control bg-primary px-5 py-2.5 text-sm font-bold text-on-primary shadow-card transition-transform active:scale-95 disabled:opacity-40"
              >
                <Play className="h-4 w-4 fill-current" />
                播放歌单
              </button>
              {!playlist.isSystem && (
                <>
                  <button
                    type="button"
                    onClick={onEditPlaylist}
                    className="inline-flex items-center gap-1.5 rounded-control border border-line bg-surface px-4 py-2.5 text-sm font-semibold text-ink hover:bg-surface-alt dark:border-line dark:bg-surface dark:text-ink"
                  >
                    <Edit3 className="h-4 w-4" />
                    编辑
                  </button>
                  <button
                    type="button"
                    onClick={onDeletePlaylist}
                    className="inline-flex items-center gap-1.5 rounded-control border border-line bg-surface px-4 py-2.5 text-sm font-semibold text-clash hover:bg-clash-soft dark:border-line dark:bg-surface"
                  >
                    <Trash2 className="h-4 w-4" />
                    删除
                  </button>
                </>
              )}
            </div>
          </div>
        </div>
      </section>

      <TrackListTable
        tracks={playlist.tracks}
        currentTrackId={currentTrackId}
        isPlaying={isPlaying}
        isFavorite={isFavorite}
        userPlaylists={userPlaylists}
        showReorder
        allowDelete
        emptyTitle="歌单还是空的"
        emptyHint="去本地曲库或右侧在线搜索抽屉，点击红心或「+ 歌单」即可收录歌曲。"
        onPlayAt={onPlayAt}
        onToggleFavorite={onToggleFavorite}
        onEnqueueNext={onEnqueueNext}
        onAddToPlaylist={onAddToPlaylist}
        onMoveTrack={onMoveTrack}
        onDeleteAt={(idx) => onRemoveTrackAt(idx)}
      />
    </div>
  );
};

export default PlaylistDetailPage;
