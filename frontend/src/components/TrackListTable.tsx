import React from 'react';
import {
  ArrowDown,
  ArrowUp,
  FolderPlus,
  Heart,
  ListPlus,
  Play,
  Trash2,
} from 'lucide-react';
import { formatDurationMs, sourceBadgeLabel } from '../data/mockData';
import { Playlist, Track } from '../types/music';
import { Artwork } from './Artwork';

export interface TrackListTableProps {
  readonly tracks: readonly Track[];
  readonly currentTrackId: string | null;
  readonly isPlaying: boolean;
  readonly isFavorite: (trackId: string) => boolean;
  readonly userPlaylists: readonly Playlist[];
  readonly showReorder?: boolean;
  readonly allowDelete?: boolean;
  readonly emptyTitle?: string;
  readonly emptyHint?: string;
  readonly onPlayAt: (index: number) => void;
  readonly onToggleFavorite: (track: Track) => void;
  readonly onEnqueueNext: (track: Track) => void;
  readonly onAddToPlaylist: (playlistId: string, track: Track) => void;
  readonly onMoveTrack?: (fromIndex: number, toIndex: number) => void;
  readonly onDeleteAt?: (index: number, track: Track) => void;
}

export const TrackListTable: React.FC<TrackListTableProps> = ({
  tracks,
  currentTrackId,
  isPlaying,
  isFavorite,
  userPlaylists,
  showReorder = false,
  allowDelete = false,
  emptyTitle = '这里暂时还没有曲目',
  emptyHint = '可以通过右侧抽屉搜索在线音乐，或导入本地音频文件夹。',
  onPlayAt,
  onToggleFavorite,
  onEnqueueNext,
  onAddToPlaylist,
  onMoveTrack,
  onDeleteAt,
}) => {
  if (tracks.length === 0) {
    return (
      <div className="rounded-card border border-dashed border-line bg-surface px-6 py-16 text-center shadow-card dark:border-line dark:bg-surface">
        <div className="mx-auto mb-4 flex h-14 w-14 items-center justify-center rounded-2xl bg-primary-soft text-primary dark:bg-primary-soft dark:text-primary">
          <FolderPlus className="h-7 w-7" />
        </div>
        <h3 className="font-display text-lg font-bold text-ink dark:text-ink">{emptyTitle}</h3>
        <p className="mx-auto mt-2 max-w-md text-sm leading-relaxed text-muted dark:text-muted">
          {emptyHint}
        </p>
      </div>
    );
  }

  return (
    <div className="overflow-hidden rounded-card border border-line bg-surface shadow-card dark:border-line dark:bg-surface">
      <div className="overflow-x-auto">
        <table className="w-full min-w-[600px] border-collapse text-left">
          <thead>
            <tr className="border-b border-line text-xs font-semibold text-muted dark:border-line dark:text-muted">
              <th className="w-12 py-3.5 pl-5 pr-2">#</th>
              <th className="py-3.5 pr-4">标题与歌手</th>
              <th className="hidden lg:table-cell py-3.5 pr-4">专辑</th>
              <th className="w-24 py-3.5 pr-4">来源</th>
              <th className="w-20 py-3.5 pr-4">时长</th>
              <th className="w-40 py-3.5 pr-5 text-right">操作</th>
            </tr>
          </thead>
          <tbody>
            {tracks.map((track, idx) => {
              const active = currentTrackId === track.id;
              const fav = isFavorite(track.id);
              const badge = sourceBadgeLabel(track.sourceType, track.providerKey, track.filePath);

              return (
                <tr
                  key={`${track.id}-${idx}`}
                  className={`group border-b border-line last:border-b-0 transition-colors duration-150 dark:border-line ${
                    active
                      ? 'bg-primary-soft/80 dark:bg-primary-soft/80'
                      : 'hover:bg-surface-alt/70 dark:hover:bg-surface-alt/70'
                  }`}
                >
                  <td className="py-3 pl-5 pr-2">
                    <button
                      type="button"
                      onClick={() => onPlayAt(idx)}
                      className="flex h-7 w-7 items-center justify-center rounded-lg"
                      title="播放此曲"
                    >
                      {active ? (
                        <span className="flex h-4 items-end gap-[2.5px]">
                          <span className={`eq-bar h-full w-[3px] rounded-full bg-primary ${!isPlaying ? 'opacity-50' : ''}`} />
                          <span className={`eq-bar eq-bar-delay-1 h-full w-[3px] rounded-full bg-clash ${!isPlaying ? 'opacity-50' : ''}`} />
                          <span className={`eq-bar eq-bar-delay-2 h-full w-[3px] rounded-full bg-primary ${!isPlaying ? 'opacity-50' : ''}`} />
                        </span>
                      ) : (
                        <>
                          <span className="tabular-mono text-xs text-muted group-hover:hidden dark:text-muted">
                            {String(idx + 1).padStart(2, '0')}
                          </span>
                          <Play className="hidden h-4 w-4 fill-primary text-primary group-hover:block" />
                        </>
                      )}
                    </button>
                  </td>

                  <td className="py-3 pr-4">
                    <div
                      onClick={() => onPlayAt(idx)}
                      className="flex cursor-pointer items-center gap-3"
                    >
                      <Artwork track={track} className="h-11 w-11" roundedClassName="rounded-xl" />
                      <div className="min-w-0">
                        <div
                          className={`truncate text-sm font-semibold ${
                            active ? 'text-primary dark:text-primary' : 'text-ink dark:text-ink'
                          }`}
                        >
                          {track.title}
                        </div>
                        <div className="truncate text-xs text-muted dark:text-muted">
                          {track.artist || '未知艺术家'}
                        </div>
                      </div>
                    </div>
                  </td>

                  <td className="hidden lg:table-cell max-w-[200px] truncate py-3 pr-4 text-sm text-muted dark:text-muted">
                    {track.album || (track.sourceType === 'local' ? '本地音乐' : '单曲')}
                  </td>

                  <td className="py-3 pr-4">
                    <span
                      className={`inline-flex rounded-full px-2.5 py-0.5 text-[11px] font-semibold ${
                        track.sourceType === 'online'
                          ? 'bg-clash-soft text-clash dark:bg-clash-soft dark:text-clash'
                          : 'bg-surface-alt text-muted dark:bg-surface-alt dark:text-muted'
                      }`}
                    >
                      {badge}
                    </span>
                  </td>

                  <td className="tabular-mono py-3 pr-4 text-xs text-muted dark:text-muted">
                    {formatDurationMs(track.durationMs)}
                  </td>

                  <td className="py-3 pr-5">
                    <div className="flex items-center justify-end gap-1">
                      <button
                        type="button"
                        onClick={() => onToggleFavorite(track)}
                        title={fav ? '取消收藏' : '加入我喜欢的音乐'}
                        className={`rounded-lg p-1.5 transition-all hover:bg-surface active:scale-90 dark:hover:bg-surface ${
                          fav ? 'text-clash dark:text-clash' : 'text-muted hover:text-clash dark:text-muted'
                        }`}
                      >
                        <Heart className={`h-4 w-4 ${fav ? 'fill-current' : ''}`} />
                      </button>

                      <button
                        type="button"
                        onClick={() => onEnqueueNext(track)}
                        title="下一首播放"
                        className="rounded-lg p-1.5 text-muted transition-colors hover:bg-surface hover:text-primary dark:text-muted dark:hover:bg-surface dark:hover:text-primary"
                      >
                        <ListPlus className="h-4 w-4" />
                      </button>

                      {userPlaylists.length > 0 && (
                        <select
                          aria-label="添加到歌单"
                          defaultValue=""
                          onChange={(e) => {
                            const pid = e.target.value;
                            if (pid) {
                              onAddToPlaylist(pid, track);
                              e.target.value = '';
                            }
                          }}
                          className="max-w-[78px] rounded-lg border border-line bg-surface-alt px-1.5 py-1 text-[11px] font-medium text-muted hover:text-ink focus:outline-none dark:border-line dark:bg-surface-alt dark:text-muted"
                        >
                          <option value="">+ 歌单</option>
                          {userPlaylists.map((pl) => (
                            <option key={pl.id} value={pl.id}>
                              {pl.name}
                            </option>
                          ))}
                        </select>
                      )}

                      {showReorder && onMoveTrack && (
                        <>
                          <button
                            type="button"
                            disabled={idx === 0}
                            onClick={() => onMoveTrack(idx, idx - 1)}
                            title="上移"
                            className="rounded-lg p-1 text-muted hover:bg-surface hover:text-ink disabled:opacity-30 dark:text-muted dark:hover:bg-surface"
                          >
                            <ArrowUp className="h-3.5 w-3.5" />
                          </button>
                          <button
                            type="button"
                            disabled={idx === tracks.length - 1}
                            onClick={() => onMoveTrack(idx, idx + 1)}
                            title="下移"
                            className="rounded-lg p-1 text-muted hover:bg-surface hover:text-ink disabled:opacity-30 dark:text-muted dark:hover:bg-surface"
                          >
                            <ArrowDown className="h-3.5 w-3.5" />
                          </button>
                        </>
                      )}

                      {allowDelete && onDeleteAt && (
                        <button
                          type="button"
                          onClick={() => onDeleteAt(idx, track)}
                          title="移除"
                          className="rounded-lg p-1.5 text-muted hover:bg-clash-soft hover:text-clash dark:text-muted dark:hover:bg-clash-soft dark:hover:text-clash"
                        >
                          <Trash2 className="h-4 w-4" />
                        </button>
                      )}
                    </div>
                  </td>
                </tr>
              );
            })}
          </tbody>
        </table>
      </div>
    </div>
  );
};

export default TrackListTable;
