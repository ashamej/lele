import { useCallback, useMemo, useState } from 'react';
import { musicApi } from '../services/api';
import { Track } from '../types/music';

export const useLibrary = (onToast: (msg: string) => void) => {
  const [tracks, setTracks] = useState<readonly Track[]>([]);
  const [folders, setFolders] = useState<readonly string[]>([]);
  const [totalDurationSec, setTotalDurationSec] = useState(0);
  const [loading, setLoading] = useState(false);
  const [localQuery, setLocalQuery] = useState('');

  const refresh = useCallback(async () => {
    setLoading(true);
    try {
      const data = await musicApi.getLocalTracks();
      setTracks(data.tracks ?? []);
      setFolders(data.folders ?? []);
      setTotalDurationSec(data.totalDurationSec ?? 0);
    } catch (err) {
      onToast(err instanceof Error ? err.message : '读取本地曲库失败');
    } finally {
      setLoading(false);
    }
  }, [onToast]);

  const importFolder = useCallback(async () => {
    setLoading(true);
    try {
      const data = await musicApi.pickLocalFolder();
      setTracks(data.tracks ?? []);
      setFolders(data.folders ?? []);
      setTotalDurationSec(data.totalDurationSec ?? 0);
      if (!data.cancelled) {
        onToast(`已扫描文件夹，新增 ${data.added ?? 0} 首本地曲目`);
      }
    } catch (err) {
      onToast(err instanceof Error ? err.message : '导入文件夹失败');
    } finally {
      setLoading(false);
    }
  }, [onToast]);

  const importFiles = useCallback(async () => {
    setLoading(true);
    try {
      const data = await musicApi.pickLocalFiles();
      setTracks(data.tracks ?? []);
      setFolders(data.folders ?? []);
      setTotalDurationSec(data.totalDurationSec ?? 0);
      if (!data.cancelled) {
        onToast(`已导入 ${data.added ?? 0} 首本地音频`);
      }
    } catch (err) {
      onToast(err instanceof Error ? err.message : '导入文件失败');
    } finally {
      setLoading(false);
    }
  }, [onToast]);

  const rescan = useCallback(async () => {
    setLoading(true);
    try {
      const data = await musicApi.rescanLocal();
      setTracks(data.tracks ?? []);
      setFolders(data.folders ?? []);
      setTotalDurationSec(data.totalDurationSec ?? 0);
      onToast('已完成本地曲库重新扫描');
    } catch (err) {
      onToast(err instanceof Error ? err.message : '重扫曲库失败');
    } finally {
      setLoading(false);
    }
  }, [onToast]);

  const removeTrack = useCallback(
    async (trackId: string) => {
      try {
        const data = await musicApi.removeLocalTrack(trackId);
        setTracks(data.tracks ?? []);
        setTotalDurationSec(data.totalDurationSec ?? 0);
        onToast('已从曲库移除该曲目');
      } catch (err) {
        onToast(err instanceof Error ? err.message : '移除曲目失败');
      }
    },
    [onToast],
  );

  const filteredLocalTracks = useMemo(() => {
    const q = localQuery.trim().toLowerCase();
    if (!q) return tracks;
    return tracks.filter(
      (t) =>
        t.title.toLowerCase().includes(q) ||
        t.artist.toLowerCase().includes(q) ||
        t.album.toLowerCase().includes(q),
    );
  }, [tracks, localQuery]);

  return {
    tracks,
    folders,
    totalDurationSec,
    loading,
    localQuery,
    setLocalQuery,
    filteredLocalTracks,
    refresh,
    importFolder,
    importFiles,
    rescan,
    removeTrack,
  };
};
