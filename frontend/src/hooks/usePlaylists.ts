import { useCallback, useMemo, useState } from 'react';
import { APP_COPY } from '../data/mockData';
import { musicApi } from '../services/api';
import { Playlist, Track } from '../types/music';

export const usePlaylists = (onToast: (msg: string) => void) => {
  const [playlists, setPlaylists] = useState<readonly Playlist[]>([]);

  const refresh = useCallback(async () => {
    try {
      const data = await musicApi.getPlaylists();
      setPlaylists(data.playlists ?? []);
    } catch (err) {
      onToast(err instanceof Error ? err.message : '加载歌单失败');
    }
  }, [onToast]);

  const favoriteIds = useMemo(() => {
    const fav = playlists.find((p) => p.id === APP_COPY.favoritesId);
    return new Set((fav?.tracks ?? []).map((t) => t.id));
  }, [playlists]);

  const isFavorite = useCallback((trackId: string) => favoriteIds.has(trackId), [favoriteIds]);

  const toggleFavorite = useCallback(
    async (track: Track) => {
      try {
        const res = await musicApi.toggleFavorite(track);
        setPlaylists(res.playlists ?? []);
        onToast(res.favorite ? `已收藏「${track.title}」` : `已取消收藏「${track.title}」`);
      } catch (err) {
        onToast(err instanceof Error ? err.message : '操作收藏失败');
      }
    },
    [onToast],
  );

  const recordRecent = useCallback(async (track: Track) => {
    try {
      const res = await musicApi.recordRecent(track);
      setPlaylists(res.playlists ?? []);
    } catch {
      // silent recent log error
    }
  }, []);

  const createPlaylist = useCallback(
    async (name: string, description: string, accentColorHex: string) => {
      try {
        const res = await musicApi.createPlaylist(name, description, accentColorHex);
        setPlaylists(res.playlists ?? []);
        onToast(`已创建歌单「${name}」`);
        return res.id;
      } catch (err) {
        onToast(err instanceof Error ? err.message : '创建歌单失败');
        return null;
      }
    },
    [onToast],
  );

  const updatePlaylist = useCallback(
    async (id: string, name: string, description: string, accentColorHex: string) => {
      try {
        const res = await musicApi.updatePlaylist(id, name, description, accentColorHex);
        setPlaylists(res.playlists ?? []);
        onToast(`已更新歌单「${name}」`);
        return true;
      } catch (err) {
        onToast(err instanceof Error ? err.message : '更新歌单失败');
        return false;
      }
    },
    [onToast],
  );

  const deletePlaylist = useCallback(
    async (id: string) => {
      try {
        const res = await musicApi.deletePlaylist(id);
        setPlaylists(res.playlists ?? []);
        onToast('已删除歌单');
        return true;
      } catch (err) {
        onToast(err instanceof Error ? err.message : '删除歌单失败');
        return false;
      }
    },
    [onToast],
  );

  const addTrackToPlaylist = useCallback(
    async (playlistId: string, track: Track) => {
      try {
        const res = await musicApi.addTrackToPlaylist(playlistId, track);
        setPlaylists(res.playlists ?? []);
        onToast(res.added > 0 ? `已加入歌单` : '该歌曲已在歌单中');
      } catch (err) {
        onToast(err instanceof Error ? err.message : '加入歌单失败');
      }
    },
    [onToast],
  );

  const removeTrackAt = useCallback(
    async (playlistId: string, index: number) => {
      try {
        const res = await musicApi.removeTrackFromPlaylist(playlistId, index);
        setPlaylists(res.playlists ?? []);
        onToast('已从歌单移除');
      } catch (err) {
        onToast(err instanceof Error ? err.message : '移除歌曲失败');
      }
    },
    [onToast],
  );

  const reorder = useCallback(
    async (playlistId: string, fromIndex: number, toIndex: number) => {
      if (fromIndex === toIndex) return;
      try {
        const res = await musicApi.reorderPlaylist(playlistId, fromIndex, toIndex);
        setPlaylists(res.playlists ?? []);
      } catch (err) {
        onToast(err instanceof Error ? err.message : '排序失败');
      }
    },
    [onToast],
  );

  const systemPlaylists = useMemo(() => playlists.filter((p) => p.isSystem), [playlists]);
  const userPlaylists = useMemo(() => playlists.filter((p) => !p.isSystem), [playlists]);

  return {
    playlists,
    systemPlaylists,
    userPlaylists,
    isFavorite,
    refresh,
    toggleFavorite,
    recordRecent,
    createPlaylist,
    updatePlaylist,
    deletePlaylist,
    addTrackToPlaylist,
    removeTrackAt,
    reorder,
  };
};
