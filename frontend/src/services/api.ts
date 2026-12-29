import { AuthState, LoginStatusResponse, LyricLine, Playlist, ProviderKey, Track } from '../types/music';

interface JsonError {
  readonly error?: string;
}

async function requestJson<T>(url: string, init?: RequestInit): Promise<T> {
  const res = await fetch(url, {
    ...init,
    headers: {
      'Content-Type': 'application/json',
      ...(init?.headers ?? {}),
    },
  });
  const data = (await res.json()) as T & JsonError;
  if (!res.ok) {
    throw new Error(data?.error || `请求失败 (${res.status})`);
  }
  return data;
}

export interface LibraryResponse {
  readonly tracks: readonly Track[];
  readonly folders: readonly string[];
  readonly totalDurationSec: number;
  readonly totalCount?: number;
  readonly cancelled?: boolean;
  readonly added?: number;
  readonly path?: string;
}

export const musicApi = {
  health: () =>
    requestJson<{
      readonly ok: boolean;
      readonly name: string;
      readonly localTrackCount: number;
      readonly playlistCount: number;
    }>('/api/health'),

  // 本地曲库
  getLocalTracks: (q?: string) =>
    requestJson<LibraryResponse>(q ? `/api/local/tracks?q=${encodeURIComponent(q)}` : '/api/local/tracks'),

  pickLocalFolder: () => requestJson<LibraryResponse>('/api/local/pick-folder', { method: 'POST' }),

  pickLocalFiles: () => requestJson<LibraryResponse>('/api/local/pick-files', { method: 'POST' }),

  rescanLocal: () => requestJson<LibraryResponse>('/api/local/rescan', { method: 'POST' }),

  removeLocalTrack: (id: string) =>
    requestJson<LibraryResponse>(`/api/local/tracks?id=${encodeURIComponent(id)}`, { method: 'DELETE' }),

  removeLocalFolder: (path: string) =>
    requestJson<{ readonly ok: boolean; readonly folders: readonly string[] }>(
      `/api/local/folders?path=${encodeURIComponent(path)}`,
      { method: 'DELETE' },
    ),

  localStreamUrl: (trackId: string) => `/api/local/stream?id=${encodeURIComponent(trackId)}`,

  localCoverUrl: (trackId: string) => `/api/local/cover?id=${encodeURIComponent(trackId)}`,

  getLocalLyrics: (trackId: string) =>
    requestJson<{ readonly lines: readonly LyricLine[]; readonly hint: string }>(
      `/api/local/lyrics?id=${encodeURIComponent(trackId)}`,
    ),

  // 在线音源
  searchOnline: (provider: ProviderKey, q: string, limit = 25) =>
    requestJson<{ readonly provider: string; readonly tracks: readonly Track[] }>(
      `/api/online/search?provider=${encodeURIComponent(provider)}&q=${encodeURIComponent(q)}&limit=${limit}`,
    ),

  resolveOnlineStream: (provider: ProviderKey, id: string) =>
    requestJson<{ readonly url: string; readonly proxyUrl: string }>(
      `/api/online/stream-url?provider=${encodeURIComponent(provider)}&id=${encodeURIComponent(id)}`,
    ),

  getOnlineLyrics: (provider: ProviderKey, id: string) =>
    requestJson<{ readonly lines: readonly LyricLine[]; readonly hint: string }>(
      `/api/online/lyrics?provider=${encodeURIComponent(provider)}&id=${encodeURIComponent(id)}`,
    ),

  onlineCoverProxyUrl: (provider: string, url: string) =>
    `/api/online/proxy-image?provider=${encodeURIComponent(provider)}&url=${encodeURIComponent(url)}`,

  getAuth: () => requestJson<AuthState>('/api/online/auth'),

  startWebLogin: (provider: ProviderKey) =>
    requestJson<LoginStatusResponse>('/api/online/auth/web-login', {
      method: 'POST',
      body: JSON.stringify({ provider }),
    }),

  getLoginStatus: () => requestJson<LoginStatusResponse>('/api/online/auth/login-status'),

  saveCookie: (provider: ProviderKey, cookie: string) =>
    requestJson<AuthState>('/api/online/auth/cookie', {
      method: 'POST',
      body: JSON.stringify({ provider, cookie }),
    }),

  logoutProvider: (provider: ProviderKey) =>
    requestJson<AuthState>(`/api/online/auth?provider=${encodeURIComponent(provider)}`, {
      method: 'DELETE',
    }),

  // 歌单 & 红心 & 最近播放
  getPlaylists: () => requestJson<{ readonly playlists: readonly Playlist[] }>('/api/playlists'),

  createPlaylist: (name: string, description: string, accentColorHex: string) =>
    requestJson<{ readonly id: string; readonly playlists: readonly Playlist[] }>('/api/playlists', {
      method: 'POST',
      body: JSON.stringify({ name, description, accentColorHex }),
    }),

  updatePlaylist: (id: string, name: string, description: string, accentColorHex: string) =>
    requestJson<{ readonly ok: boolean; readonly playlists: readonly Playlist[] }>(
      `/api/playlists/${encodeURIComponent(id)}`,
      {
        method: 'PUT',
        body: JSON.stringify({ name, description, accentColorHex }),
      },
    ),

  deletePlaylist: (id: string) =>
    requestJson<{ readonly ok: boolean; readonly playlists: readonly Playlist[] }>(
      `/api/playlists/${encodeURIComponent(id)}`,
      { method: 'DELETE' },
    ),

  addTrackToPlaylist: (playlistId: string, track: Track) =>
    requestJson<{ readonly added: number; readonly playlists: readonly Playlist[] }>(
      `/api/playlists/${encodeURIComponent(playlistId)}/tracks`,
      {
        method: 'POST',
        body: JSON.stringify({ track }),
      },
    ),

  removeTrackFromPlaylist: (playlistId: string, index: number) =>
    requestJson<{ readonly ok: boolean; readonly playlists: readonly Playlist[] }>(
      `/api/playlists/${encodeURIComponent(playlistId)}/tracks/${index}`,
      { method: 'DELETE' },
    ),

  reorderPlaylist: (playlistId: string, fromIndex: number, toIndex: number) =>
    requestJson<{ readonly ok: boolean; readonly playlists: readonly Playlist[] }>(
      `/api/playlists/${encodeURIComponent(playlistId)}/reorder`,
      {
        method: 'PUT',
        body: JSON.stringify({ fromIndex, toIndex }),
      },
    ),

  toggleFavorite: (track: Track) =>
    requestJson<{ readonly favorite: boolean; readonly playlists: readonly Playlist[] }>(
      '/api/favorites/toggle',
      {
        method: 'POST',
        body: JSON.stringify({ track }),
      },
    ),

  recordRecent: (track: Track) =>
    requestJson<{ readonly ok: boolean; readonly playlists: readonly Playlist[] }>('/api/recent', {
      method: 'POST',
      body: JSON.stringify({ track }),
    }),
};

export const resolveTrackCoverUrl = (track: Track | null | undefined): string | null => {
  if (!track) return null;
  if (track.sourceType === 'local') {
    return track.hasEmbeddedCover || track.coverCachePath ? musicApi.localCoverUrl(track.id) : null;
  }
  if (track.coverUrl) {
    return musicApi.onlineCoverProxyUrl(track.providerKey, track.coverUrl);
  }
  return null;
};
