import React from 'react';
import {
  Clock,
  Compass,
  FolderPlus,
  Heart,
  Library,
  Plus,
} from 'lucide-react';
import { APP_COPY } from '../data/mockData';
import { Playlist, ViewKey } from '../types/music';

export interface SidebarNavProps {
  readonly activeView: ViewKey;
  readonly systemPlaylists: readonly Playlist[];
  readonly userPlaylists: readonly Playlist[];
  readonly localCount: number;
  readonly onSelectView: (view: ViewKey) => void;
  readonly onNewPlaylist: () => void;
  readonly onImportFolder: () => void;
}

export const SidebarNav: React.FC<SidebarNavProps> = ({
  activeView,
  systemPlaylists,
  userPlaylists,
  localCount,
  onSelectView,
  onNewPlaylist,
  onImportFolder,
}) => {
  const favPlaylist = systemPlaylists.find((p) => p.id === APP_COPY.favoritesId);
  const recentPlaylist = systemPlaylists.find((p) => p.id === APP_COPY.recentId);

  const isLibrary = activeView.type === 'library';
  const isDiscover = activeView.type === 'discover';
  const activePlaylistId = activeView.type === 'playlist' ? activeView.playlistId : null;

  const navBtnClass = (active: boolean) =>
    `group flex w-full items-center justify-between rounded-control px-3.5 py-2.5 text-sm font-medium transition-all duration-200 ease-spring active:scale-[0.98] ${
      active
        ? 'bg-primary-soft text-primary dark:bg-primary-soft dark:text-primary'
        : 'text-muted hover:bg-surface-alt hover:text-ink dark:text-muted dark:hover:bg-surface-alt dark:hover:text-ink'
    }`;

  return (
    <aside className="hidden md:flex w-[240px] shrink-0 flex-col border-r border-line bg-surface/95 px-4 py-5 dark:border-line dark:bg-surface/95">
      {/* 品牌标志 */}
      <button
        type="button"
        onClick={() => onSelectView({ type: 'library' })}
        className="mb-6 flex items-center gap-3 rounded-control px-1.5 py-1 text-left transition-transform duration-200 ease-spring active:scale-[0.98]"
      >
        <div className="relative flex h-10 w-10 items-center justify-center rounded-2xl bg-primary text-on-primary shadow-card">
          <div className="h-4 w-4 rounded-full bg-surface" />
          <div className="absolute -bottom-0.5 -right-0.5 h-3.5 w-3.5 rounded-full border-2 border-surface bg-clash" />
        </div>
        <div>
          <div className="font-display text-lg font-bold leading-tight tracking-tight text-ink dark:text-ink">
            {APP_COPY.brandName}
          </div>
          <div className="text-[11px] font-medium tracking-wider text-muted dark:text-muted">
            {APP_COPY.brandSubtitle}
          </div>
        </div>
      </button>

      {/* 主导航 */}
      <nav className="space-y-1">
        <button type="button" onClick={() => onSelectView({ type: 'library' })} className={navBtnClass(isLibrary)}>
          <span className="flex items-center gap-3">
            <Library className="h-4 w-4" />
            <span>本地曲库</span>
          </span>
          <span className="tabular-mono rounded-full bg-surface px-2 py-0.5 text-[11px] text-muted dark:bg-surface-alt dark:text-muted">
            {localCount}
          </span>
        </button>

        <button type="button" onClick={() => onSelectView({ type: 'discover' })} className={navBtnClass(isDiscover)}>
          <span className="flex items-center gap-3">
            <Compass className="h-4 w-4" />
            <span>在线发现</span>
          </span>
          <span className="h-2 w-2 rounded-full bg-clash" />
        </button>

        {favPlaylist && (
          <button
            type="button"
            onClick={() => onSelectView({ type: 'playlist', playlistId: favPlaylist.id })}
            className={navBtnClass(activePlaylistId === favPlaylist.id)}
          >
            <span className="flex items-center gap-3">
              <Heart className="h-4 w-4 text-clash" />
              <span className="truncate">{favPlaylist.name}</span>
            </span>
            <span className="tabular-mono text-[11px] text-muted dark:text-muted">
              {favPlaylist.tracks.length}
            </span>
          </button>
        )}

        {recentPlaylist && (
          <button
            type="button"
            onClick={() => onSelectView({ type: 'playlist', playlistId: recentPlaylist.id })}
            className={navBtnClass(activePlaylistId === recentPlaylist.id)}
          >
            <span className="flex items-center gap-3">
              <Clock className="h-4 w-4" />
              <span className="truncate">{recentPlaylist.name}</span>
            </span>
            <span className="tabular-mono text-[11px] text-muted dark:text-muted">
              {recentPlaylist.tracks.length}
            </span>
          </button>
        )}
      </nav>

      <div className="my-5 h-px bg-line dark:bg-line" />

      {/* 自定义歌单 */}
      <div className="mb-2 flex items-center justify-between px-2">
        <span className="text-xs font-semibold tracking-wide text-muted dark:text-muted">我的歌单</span>
        <span className="tabular-mono text-[11px] text-muted dark:text-muted">{userPlaylists.length}</span>
      </div>

      <div className="nice-scroll flex-1 space-y-1 overflow-y-auto pr-1">
        {userPlaylists.length === 0 ? (
          <p className="px-2 py-3 text-xs leading-relaxed text-muted dark:text-muted">
            还没有自定义歌单，点击下方新建一个专属撞色歌单。
          </p>
        ) : (
          userPlaylists.map((pl) => {
            const active = activePlaylistId === pl.id;
            return (
              <button
                key={pl.id}
                type="button"
                onClick={() => onSelectView({ type: 'playlist', playlistId: pl.id })}
                className={navBtnClass(active)}
              >
                <span className="flex min-w-0 items-center gap-3">
                  <span
                    className="h-3.5 w-3.5 shrink-0 rounded-[5px]"
                    style={{ backgroundColor: pl.accentColorHex || 'var(--accent-primary)' }}
                  />
                  <span className="truncate">{pl.name}</span>
                </span>
                <span className="tabular-mono ml-2 text-[11px] text-muted dark:text-muted">
                  {pl.tracks.length}
                </span>
              </button>
            );
          })
        )}
      </div>

      {/* 底部操作 */}
      <div className="mt-4 space-y-2 border-t border-line pt-4 dark:border-line">
        <button
          type="button"
          onClick={onNewPlaylist}
          className="flex w-full items-center justify-center gap-2 rounded-control bg-primary-soft px-3 py-2.5 text-sm font-semibold text-primary transition-all duration-200 ease-spring hover:brightness-95 active:scale-[0.98] dark:bg-primary-soft dark:text-primary"
        >
          <Plus className="h-4 w-4" />
          <span>新建歌单</span>
        </button>
        <button
          type="button"
          onClick={onImportFolder}
          className="flex w-full items-center justify-center gap-2 rounded-control border border-line bg-surface px-3 py-2.5 text-sm font-medium text-ink transition-all duration-200 ease-spring hover:bg-surface-alt active:scale-[0.98] dark:border-line dark:bg-surface dark:text-ink dark:hover:bg-surface-alt"
        >
          <FolderPlus className="h-4 w-4 text-clash" />
          <span>导入音乐文件夹</span>
        </button>
      </div>
    </aside>
  );
};

export default SidebarNav;
