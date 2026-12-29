export type SourceType = 'local' | 'online';
export type ProviderKey = 'netease' | 'qq' | 'kuwo';
export type PaletteKey = 'mint' | 'ultramarine' | 'seasalt';
export type ThemeMode = 'light' | 'dark';
export type PlayMode = 'sequential' | 'loopAll' | 'repeatOne' | 'shuffle';
export type SearchDrawerMode = 'local' | 'online';
export type ViewKey =
  | { readonly type: 'library' }
  | { readonly type: 'discover' }
  | { readonly type: 'playlist'; readonly playlistId: string };

export interface Track {
  readonly id: string;
  readonly sourceType: SourceType;
  readonly title: string;
  readonly artist: string;
  readonly album: string;
  readonly durationMs: number;
  readonly filePath: string;
  readonly coverCachePath: string;
  readonly hasEmbeddedCover: boolean;
  readonly providerKey: string;
  readonly onlineId: string;
  readonly coverUrl: string;
  readonly addedAt: number;
}

export interface Playlist {
  readonly id: string;
  readonly name: string;
  readonly description: string;
  readonly accentColorHex: string;
  readonly isSystem: boolean;
  readonly createdAt: number;
  readonly totalDurationSec: number;
  readonly tracks: readonly Track[];
}

export interface LyricLine {
  readonly timeMs: number;
  readonly text: string;
}

export interface AuthState {
  readonly netease: boolean;
  readonly qq: boolean;
  readonly kuwo: boolean;
}

export interface LoginStatusResponse extends AuthState {
  readonly status: 'idle' | 'pending' | 'succeeded' | 'failed';
  readonly platform: string;
  readonly message: string;
}
