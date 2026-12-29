import React from 'react';
import { Heart, Play } from 'lucide-react';
import { formatDurationMs, sourceBadgeLabel } from '../data/mockData';
import { Track } from '../types/music';
import { Artwork } from './Artwork';

export interface TrackGridCardsProps {
  readonly tracks: readonly Track[];
  readonly currentTrackId: string | null;
  readonly isFavorite: (trackId: string) => boolean;
  readonly onPlayAt: (index: number) => void;
  readonly onToggleFavorite: (track: Track) => void;
}

export const TrackGridCards: React.FC<TrackGridCardsProps> = ({
  tracks,
  currentTrackId,
  isFavorite,
  onPlayAt,
  onToggleFavorite,
}) => {
  return (
    <div className="grid grid-cols-2 gap-4 sm:grid-cols-3 lg:grid-cols-4 2xl:grid-cols-5">
      {tracks.map((track, idx) => {
        const active = currentTrackId === track.id;
        const fav = isFavorite(track.id);
        return (
          <div
            key={`${track.id}-${idx}`}
            className={`group flex flex-col rounded-card border p-3.5 shadow-card transition-all duration-300 ease-spring hover:-translate-y-1 ${
              active
                ? 'border-primary bg-primary-soft/60 dark:border-primary dark:bg-primary-soft/50'
                : 'border-line bg-surface dark:border-line dark:bg-surface'
            }`}
          >
            <div className="relative mb-3 aspect-square w-full overflow-hidden rounded-2xl">
              <Artwork track={track} className="h-full w-full" roundedClassName="rounded-2xl" />
              <button
                type="button"
                onClick={() => onPlayAt(idx)}
                aria-label={`播放 ${track.title}`}
                className="absolute bottom-2.5 right-2.5 flex h-10 w-10 translate-y-2 items-center justify-center rounded-full bg-primary text-on-primary opacity-0 shadow-card transition-all duration-200 ease-spring hover:scale-105 group-hover:translate-y-0 group-hover:opacity-100"
              >
                <Play className="ml-0.5 h-4 w-4 fill-current" />
              </button>
              <span className="absolute left-2.5 top-2.5 rounded-full bg-surface/90 px-2 py-0.5 text-[10px] font-bold text-ink backdrop-blur dark:bg-surface/90 dark:text-ink">
                {sourceBadgeLabel(track.sourceType, track.providerKey, track.filePath)}
              </span>
            </div>

            <div className="flex items-start justify-between gap-2">
              <div className="min-w-0 flex-1">
                <div className={`truncate text-sm font-bold ${active ? 'text-primary dark:text-primary' : 'text-ink dark:text-ink'}`}>
                  {track.title}
                </div>
                <div className="mt-0.5 truncate text-xs text-muted dark:text-muted">
                  {track.artist || '未知艺术家'}
                </div>
              </div>
              <button
                type="button"
                onClick={() => onToggleFavorite(track)}
                className={`rounded-lg p-1 transition-transform active:scale-90 ${
                  fav ? 'text-clash dark:text-clash' : 'text-muted hover:text-clash dark:text-muted'
                }`}
              >
                <Heart className={`h-4 w-4 ${fav ? 'fill-current' : ''}`} />
              </button>
            </div>
            <div className="tabular-mono mt-2 text-[11px] text-muted dark:text-muted">
              {formatDurationMs(track.durationMs)}
            </div>
          </div>
        );
      })}
    </div>
  );
};

export default TrackGridCards;
