import React, { useEffect, useState } from 'react';
import { resolveTrackCoverUrl } from '../services/api';
import { Track } from '../types/music';
import { GenerativeCover } from './GenerativeCover';

export interface ArtworkProps {
  readonly track: Track | null | undefined;
  readonly className?: string;
  readonly roundedClassName?: string;
}

export const Artwork: React.FC<ArtworkProps> = ({
  track,
  className = 'h-11 w-11',
  roundedClassName = 'rounded-xl',
}) => {
  const url = resolveTrackCoverUrl(track);
  const [failed, setFailed] = useState(false);

  useEffect(() => {
    setFailed(false);
  }, [url]);

  if (!url || failed) {
    return (
      <GenerativeCover
        seed={track?.id || track?.title || 'lele'}
        className={`shrink-0 ${className} ${roundedClassName}`}
      />
    );
  }

  return (
    <img
      src={url}
      alt={track?.title || '专辑封面'}
      onError={() => setFailed(true)}
      className={`shrink-0 object-cover bg-surface-alt dark:bg-surface-alt ${className} ${roundedClassName}`}
    />
  );
};

export default Artwork;
