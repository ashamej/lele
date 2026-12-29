import { useCallback, useEffect, useRef, useState } from 'react';
import { musicApi } from '../services/api';
import { LyricLine, PlayMode, ProviderKey, Track } from '../types/music';

interface UseAudioPlayerOptions {
  readonly onRecordRecent: (track: Track) => void;
  readonly onToast: (msg: string) => void;
  readonly onToggleDrawer: () => void;
}

const MODE_ORDER: readonly PlayMode[] = ['loopAll', 'sequential', 'repeatOne', 'shuffle'];

export const useAudioPlayer = ({ onRecordRecent, onToast, onToggleDrawer }: UseAudioPlayerOptions) => {
  const audioRef = useRef<HTMLAudioElement | null>(null);
  const [queue, setQueue] = useState<readonly Track[]>([]);
  const [queueIndex, setQueueIndex] = useState(-1);
  const [isPlaying, setIsPlaying] = useState(false);
  const [loadingTrack, setLoadingTrack] = useState(false);
  const [positionMs, setPositionMs] = useState(0);
  const [durationMs, setDurationMs] = useState(0);
  const [volume, setVolumeState] = useState(0.8);
  const [muted, setMuted] = useState(false);
  const [playMode, setPlayMode] = useState<PlayMode>('loopAll');
  const [lyrics, setLyrics] = useState<readonly LyricLine[]>([]);
  const [lyricHint, setLyricHint] = useState('播放曲目后自动同步歌词');

  const requestSeqRef = useRef(0);
  const currentTrack = queueIndex >= 0 && queueIndex < queue.length ? queue[queueIndex] : null;

  const loadLyricsForTrack = useCallback(async (track: Track, seq: number) => {
    setLyrics([]);
    setLyricHint('正在加载歌词…');
    try {
      const res =
        track.sourceType === 'local'
          ? await musicApi.getLocalLyrics(track.id)
          : await musicApi.getOnlineLyrics(track.providerKey as ProviderKey, track.onlineId);
      if (seq !== requestSeqRef.current) return;
      setLyrics(res.lines ?? []);
      setLyricHint(res.hint || (res.lines?.length ? '' : '暂无歌词'));
    } catch {
      if (seq !== requestSeqRef.current) return;
      setLyrics([]);
      setLyricHint('暂无歌词');
    }
  }, []);

  const startTrack = useCallback(
    async (track: Track) => {
      const audio = audioRef.current;
      if (!audio) return;

      const seq = ++requestSeqRef.current;
      setLoadingTrack(true);
      setPositionMs(0);
      setDurationMs(track.durationMs > 0 ? track.durationMs : 0);

      void loadLyricsForTrack(track, seq);

      try {
        let src = '';
        if (track.sourceType === 'local') {
          src = musicApi.localStreamUrl(track.id);
        } else {
          const resolved = await musicApi.resolveOnlineStream(
            track.providerKey as ProviderKey,
            track.onlineId,
          );
          if (seq !== requestSeqRef.current) return;
          src = resolved.proxyUrl;
        }

        if (seq !== requestSeqRef.current) return;
        audio.src = src;
        audio.volume = muted ? 0 : volume;
        await audio.play();
        setIsPlaying(true);
        onRecordRecent(track);
      } catch (err) {
        if (seq !== requestSeqRef.current) return;
        setIsPlaying(false);
        onToast(err instanceof Error ? err.message : '无法播放该曲目，可能需要登录或会员');
      } finally {
        if (seq === requestSeqRef.current) setLoadingTrack(false);
      }
    },
    [loadLyricsForTrack, muted, onRecordRecent, onToast, volume],
  );

  const playTrackList = useCallback(
    (tracks: readonly Track[], startIndex = 0) => {
      if (!tracks.length) return;
      const safeIdx = Math.max(0, Math.min(startIndex, tracks.length - 1));
      setQueue(tracks);
      setQueueIndex(safeIdx);
      void startTrack(tracks[safeIdx]);
    },
    [startTrack],
  );

  const playSingle = useCallback(
    (track: Track) => {
      setQueue((prev) => {
        const existingIdx = prev.findIndex((item) => item.id === track.id);
        if (existingIdx >= 0) {
          setQueueIndex(existingIdx);
          return prev;
        }
        const next = [track, ...prev];
        setQueueIndex(0);
        return next;
      });
      void startTrack(track);
    },
    [startTrack],
  );

  const playQueueIndex = useCallback(
    (index: number) => {
      if (index < 0 || index >= queue.length) return;
      setQueueIndex(index);
      void startTrack(queue[index]);
    },
    [queue, startTrack],
  );

  const enqueueNext = useCallback(
    (track: Track) => {
      setQueue((prev) => {
        if (!prev.length) {
          setQueueIndex(0);
          void startTrack(track);
          return [track];
        }
        const filtered = prev.filter((item) => item.id !== track.id);
        const insertAt = Math.min(queueIndex + 1, filtered.length);
        const next = [...filtered.slice(0, insertAt), track, ...filtered.slice(insertAt)];
        return next;
      });
      onToast(`已设为下一首播放：「${track.title}」`);
    },
    [onToast, queueIndex, startTrack],
  );

  const appendToQueue = useCallback(
    (track: Track) => {
      setQueue((prev) => {
        if (prev.some((item) => item.id === track.id)) {
          onToast('该曲目已在播放队列中');
          return prev;
        }
        onToast(`已加入播放队列：「${track.title}」`);
        return [...prev, track];
      });
    },
    [onToast],
  );

  const removeFromQueue = useCallback(
    (index: number) => {
      setQueue((prev) => {
        if (index < 0 || index >= prev.length) return prev;
        const next = prev.filter((_, i) => i !== index);
        if (index < queueIndex) {
          setQueueIndex((i) => Math.max(0, i - 1));
        } else if (index === queueIndex) {
          if (!next.length) {
            setQueueIndex(-1);
            audioRef.current?.pause();
            setIsPlaying(false);
          } else {
            const safe = Math.min(index, next.length - 1);
            setQueueIndex(safe);
            void startTrack(next[safe]);
          }
        }
        return next;
      });
    },
    [queueIndex, startTrack],
  );

  const clearQueue = useCallback(() => {
    audioRef.current?.pause();
    setQueue([]);
    setQueueIndex(-1);
    setIsPlaying(false);
    setPositionMs(0);
    setDurationMs(0);
    setLyrics([]);
    setLyricHint('播放队列已清空');
  }, []);

  const chooseNextIndex = useCallback(
    (fromAutoEnd: boolean): number => {
      if (!queue.length) return -1;
      if (fromAutoEnd && playMode === 'repeatOne') return queueIndex;
      if (playMode === 'shuffle' && queue.length > 1) {
        let candidate = queueIndex;
        while (candidate === queueIndex) {
          candidate = Math.floor(Math.random() * queue.length);
        }
        return candidate;
      }
      if (queueIndex + 1 < queue.length) return queueIndex + 1;
      if (playMode === 'loopAll' || !fromAutoEnd) return 0;
      return -1;
    },
    [playMode, queue.length, queueIndex],
  );

  const next = useCallback(
    (fromAutoEnd = false) => {
      const idx = chooseNextIndex(fromAutoEnd);
      if (idx < 0) {
        setIsPlaying(false);
        return;
      }
      setQueueIndex(idx);
      void startTrack(queue[idx]);
    },
    [chooseNextIndex, queue, startTrack],
  );

  const previous = useCallback(() => {
    if (!queue.length) return;
    if (positionMs > 4000 && audioRef.current) {
      audioRef.current.currentTime = 0;
      setPositionMs(0);
      return;
    }
    const idx = queueIndex <= 0 ? queue.length - 1 : queueIndex - 1;
    setQueueIndex(idx);
    void startTrack(queue[idx]);
  }, [positionMs, queue, queueIndex, startTrack]);

  const togglePlayPause = useCallback(() => {
    const audio = audioRef.current;
    if (!audio) return;
    if (!currentTrack) {
      if (queue.length) playQueueIndex(0);
      return;
    }
    if (audio.paused) {
      void audio.play().catch(() => {
        onToast('播放已暂停，请重新点击播放');
      });
    } else {
      audio.pause();
    }
  }, [currentTrack, onToast, playQueueIndex, queue.length]);

  const seekTo = useCallback((ms: number) => {
    const audio = audioRef.current;
    if (!audio) return;
    const clamped = Math.max(0, ms);
    audio.currentTime = clamped / 1000;
    setPositionMs(clamped);
  }, []);

  const seekRelative = useCallback(
    (deltaMs: number) => {
      const maxDur = durationMs > 0 ? durationMs : positionMs + 10000;
      seekTo(Math.min(maxDur, Math.max(0, positionMs + deltaMs)));
    },
    [durationMs, positionMs, seekTo],
  );

  const setVolume = useCallback((nextVol: number) => {
    const v = Math.max(0, Math.min(1, nextVol));
    setVolumeState(v);
    if (v > 0) setMuted(false);
    if (audioRef.current) {
      audioRef.current.volume = v;
    }
  }, []);

  const toggleMute = useCallback(() => {
    setMuted((prev) => {
      const nextMuted = !prev;
      if (audioRef.current) {
        audioRef.current.volume = nextMuted ? 0 : volume;
      }
      return nextMuted;
    });
  }, [volume]);

  const cyclePlayMode = useCallback(() => {
    setPlayMode((prev) => MODE_ORDER[(MODE_ORDER.indexOf(prev) + 1) % MODE_ORDER.length]);
  }, []);

  // 绑定 audio 事件
  useEffect(() => {
    const audio = new Audio();
    audio.preload = 'metadata';
    audio.volume = volume;
    audioRef.current = audio;

    const handleTime = () => setPositionMs(audio.currentTime * 1000);
    const handleDur = () => {
      if (Number.isFinite(audio.duration) && audio.duration > 0) {
        setDurationMs(audio.duration * 1000);
      }
    };
    const handlePlay = () => setIsPlaying(true);
    const handlePause = () => setIsPlaying(false);

    audio.addEventListener('timeupdate', handleTime);
    audio.addEventListener('durationchange', handleDur);
    audio.addEventListener('play', handlePlay);
    audio.addEventListener('pause', handlePause);

    return () => {
      audio.pause();
      audio.removeEventListener('timeupdate', handleTime);
      audio.removeEventListener('durationchange', handleDur);
      audio.removeEventListener('play', handlePlay);
      audio.removeEventListener('pause', handlePause);
    };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  // ended 事件使用最新 next
  useEffect(() => {
    const audio = audioRef.current;
    if (!audio) return;
    const onEnded = () => next(true);
    audio.addEventListener('ended', onEnded);
    return () => audio.removeEventListener('ended', onEnded);
  }, [next]);

  // 全局快捷键
  useEffect(() => {
    const onKeyDown = (e: KeyboardEvent) => {
      const target = e.target as HTMLElement | null;
      const inInput =
        target && (target.tagName === 'INPUT' || target.tagName === 'TEXTAREA' || target.isContentEditable);

      if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') {
        e.preventDefault();
        onToggleDrawer();
        return;
      }
      if (inInput) return;

      if (e.code === 'Space') {
        e.preventDefault();
        togglePlayPause();
      } else if (e.key === 'ArrowRight') {
        e.preventDefault();
        if (e.ctrlKey) next(false);
        else seekRelative(5000);
      } else if (e.key === 'ArrowLeft') {
        e.preventDefault();
        if (e.ctrlKey) previous();
        else seekRelative(-5000);
      }
    };
    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, [next, onToggleDrawer, previous, seekRelative, togglePlayPause]);

  return {
    queue,
    queueIndex,
    currentTrack,
    isPlaying,
    loadingTrack,
    positionMs,
    durationMs,
    volume,
    muted,
    playMode,
    lyrics,
    lyricHint,
    playTrackList,
    playSingle,
    playQueueIndex,
    enqueueNext,
    appendToQueue,
    removeFromQueue,
    clearQueue,
    togglePlayPause,
    next,
    previous,
    seekTo,
    setVolume,
    toggleMute,
    cyclePlayMode,
  };
};
