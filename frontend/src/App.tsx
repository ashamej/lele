import React, { useCallback, useEffect, useState } from 'react';
import { CookieAuthModal } from './components/CookieAuthModal';
import { NowPlayingSheet } from './components/NowPlayingSheet';
import { PlayerDockBar } from './components/PlayerDockBar';
import { PlaylistModal } from './components/PlaylistModal';
import { SearchModeDrawer } from './components/SearchModeDrawer';
import { SidebarNav } from './components/SidebarNav';
import { TopHeaderBar } from './components/TopHeaderBar';
import { APP_COPY } from './data/mockData';
import { useAudioPlayer } from './hooks/useAudioPlayer';
import { useLibrary } from './hooks/useLibrary';
import { useOnlineSearch } from './hooks/useOnlineSearch';
import { usePlaylists } from './hooks/usePlaylists';
import { useSearchDrawer } from './hooks/useSearchDrawer';
import { useThemeRipple } from './hooks/useThemeRipple';
import { DiscoverPage } from './pages/DiscoverPage';
import { LibraryPage } from './pages/LibraryPage';
import { PlaylistDetailPage } from './pages/PlaylistDetailPage';
import { Playlist, ProviderKey, ViewKey } from './types/music';

export interface AppProps {
  readonly className?: string;
}

export const App: React.FC<AppProps> = () => {
  const [activeView, setActiveView] = useState<ViewKey>({ type: 'library' });
  const [viewMode, setViewMode] = useState<'list' | 'grid'>('list');
  const [nowPlayingOpen, setNowPlayingOpen] = useState(false);
  const [nowPlayingTab, setNowPlayingTab] = useState<'lyrics' | 'queue'>('lyrics');
  const [playlistModalOpen, setPlaylistModalOpen] = useState(false);
  const [editingPlaylist, setEditingPlaylist] = useState<Playlist | null>(null);
  const [authModalProvider, setAuthModalProvider] = useState<ProviderKey | null>(null);
  const [toast, setToast] = useState<string | null>(null);

  const showToast = useCallback((msg: string) => {
    setToast(msg);
  }, []);

  useEffect(() => {
    if (!toast) return;
    const t = window.setTimeout(() => setToast(null), 2800);
    return () => window.clearTimeout(t);
  }, [toast]);

  const theme = useThemeRipple();
  const drawer = useSearchDrawer();
  const library = useLibrary(showToast);
  const playlists = usePlaylists(showToast);
  const online = useOnlineSearch(showToast);
  const player = useAudioPlayer({
    onRecordRecent: playlists.recordRecent,
    onToast: showToast,
    onToggleDrawer: drawer.toggleOpen,
  });

  useEffect(() => {
    void library.refresh();
    void playlists.refresh();
    void online.refreshAuth();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const currentPlaylist =
    activeView.type === 'playlist'
      ? playlists.playlists.find((p) => p.id === activeView.playlistId) ?? null
      : null;

  const headerTitle =
    activeView.type === 'library'
      ? APP_COPY.localLibraryTitle
      : activeView.type === 'discover'
      ? APP_COPY.discoverTitle
      : currentPlaylist?.name ?? APP_COPY.localLibraryTitle;

  const headerCount =
    activeView.type === 'library'
      ? library.tracks.length
      : activeView.type === 'playlist'
      ? currentPlaylist?.tracks.length
      : undefined;

  return (
    <div className="flex h-screen w-full overflow-hidden bg-canvas text-ink dark:bg-canvas dark:text-ink">
      {/* 左侧导航轨 */}
      <SidebarNav
        activeView={activeView}
        systemPlaylists={playlists.systemPlaylists}
        userPlaylists={playlists.userPlaylists}
        localCount={library.tracks.length}
        onSelectView={setActiveView}
        onNewPlaylist={() => {
          setEditingPlaylist(null);
          setPlaylistModalOpen(true);
        }}
        onImportFolder={library.importFolder}
      />

      {/* 主内容区域（抽屉展开时在宽屏下自动让出右侧空间避免遮挡操作按钮） */}
      <div
        className={`flex min-w-0 flex-1 flex-col transition-[margin-right] duration-500 ease-spring ${
          drawer.isOpen ? 'xl:mr-[392px]' : 'md:mr-10'
        }`}
      >
        <TopHeaderBar
          title={headerTitle}
          badgeCount={headerCount}
          showViewToggle={activeView.type === 'library'}
          viewMode={viewMode}
          onChangeViewMode={setViewMode}
          palette={theme.palette}
          mode={theme.mode}
          onSelectPalette={theme.selectPalette}
          onToggleMode={theme.toggleMode}
          drawerOpen={drawer.isOpen}
          onToggleDrawer={drawer.toggleOpen}
        />

        <main className="nice-scroll flex-1 overflow-y-auto px-5 py-6 sm:px-7">
          <div className="mx-auto max-w-[1160px]">
            {activeView.type === 'library' && (
              <LibraryPage
                tracks={library.tracks}
                totalDurationSec={library.totalDurationSec}
                viewMode={viewMode}
                loading={library.loading}
                currentTrackId={player.currentTrack?.id ?? null}
                isPlaying={player.isPlaying}
                isFavorite={playlists.isFavorite}
                userPlaylists={playlists.userPlaylists}
                onPlayAll={() => player.playTrackList(library.tracks, 0)}
                onPlayAt={(idx) => player.playTrackList(library.tracks, idx)}
                onImportFolder={library.importFolder}
                onImportFiles={library.importFiles}
                onRescan={library.rescan}
                onToggleFavorite={playlists.toggleFavorite}
                onEnqueueNext={player.enqueueNext}
                onAddToPlaylist={playlists.addTrackToPlaylist}
                onRemoveTrack={library.removeTrack}
              />
            )}

            {activeView.type === 'discover' && (
              <DiscoverPage
                auth={online.auth}
                activeProvider={online.provider}
                onQuickSearchOnline={(kw, targetProvider) => {
                  drawer.openWithMode('online');
                  void online.search(kw, targetProvider);
                }}
                onOpenDrawerOnline={() => drawer.openWithMode('online')}
                onOpenAuthModal={(p) => setAuthModalProvider(p)}
              />
            )}

            {activeView.type === 'playlist' && currentPlaylist && (
              <PlaylistDetailPage
                playlist={currentPlaylist}
                userPlaylists={playlists.userPlaylists}
                currentTrackId={player.currentTrack?.id ?? null}
                isPlaying={player.isPlaying}
                isFavorite={playlists.isFavorite}
                onPlayAll={() => player.playTrackList(currentPlaylist.tracks, 0)}
                onPlayAt={(idx) => player.playTrackList(currentPlaylist.tracks, idx)}
                onToggleFavorite={playlists.toggleFavorite}
                onEnqueueNext={player.enqueueNext}
                onAddToPlaylist={playlists.addTrackToPlaylist}
                onMoveTrack={(fromIdx, toIdx) => void playlists.reorder(currentPlaylist.id, fromIdx, toIdx)}
                onRemoveTrackAt={(idx) => void playlists.removeTrackAt(currentPlaylist.id, idx)}
                onEditPlaylist={() => {
                  setEditingPlaylist(currentPlaylist);
                  setPlaylistModalOpen(true);
                }}
                onDeletePlaylist={async () => {
                  const ok = await playlists.deletePlaylist(currentPlaylist.id);
                  if (ok) setActiveView({ type: 'library' });
                }}
              />
            )}
          </div>
        </main>
      </div>

      {/* 界面侧面可滑动抽屉滑块：本地曲库 <-> 在线搜索 */}
      <SearchModeDrawer
        isOpen={drawer.isOpen}
        mode={drawer.mode}
        onToggleOpen={drawer.toggleOpen}
        onSwitchMode={drawer.switchMode}
        localQuery={library.localQuery}
        onLocalQueryChange={library.setLocalQuery}
        localResults={library.filteredLocalTracks}
        totalLocalCount={library.tracks.length}
        onImportFolder={library.importFolder}
        provider={online.provider}
        onSwitchProvider={online.switchProvider}
        onlineQuery={online.query}
        onOnlineQueryChange={online.setQuery}
        onOnlineSearch={(kw, p) => void online.search(kw, p)}
        onlineResults={online.results}
        onlineSearching={online.searching}
        onlineHasSearched={online.hasSearched}
        onlineError={online.error}
        auth={online.auth}
        onOpenAuthModal={(p) => setAuthModalProvider(p)}
        currentTrackId={player.currentTrack?.id ?? null}
        isFavorite={playlists.isFavorite}
        onPlayTrack={(track, listContext, idx) => {
          if (listContext && typeof idx === 'number') {
            player.playTrackList(listContext, idx);
          } else {
            player.playSingle(track);
          }
        }}
        onEnqueueNext={player.enqueueNext}
        onToggleFavorite={playlists.toggleFavorite}
      />

      {/* 底部悬浮播放控制栏 */}
      <PlayerDockBar
        currentTrack={player.currentTrack}
        isPlaying={player.isPlaying}
        loadingTrack={player.loadingTrack}
        positionMs={player.positionMs}
        durationMs={player.durationMs}
        volume={player.volume}
        muted={player.muted}
        playMode={player.playMode}
        isFavorite={player.currentTrack ? playlists.isFavorite(player.currentTrack.id) : false}
        drawerOpen={drawer.isOpen}
        onTogglePlayPause={player.togglePlayPause}
        onPrevious={player.previous}
        onNext={() => player.next(false)}
        onSeek={player.seekTo}
        onSetVolume={player.setVolume}
        onToggleMute={player.toggleMute}
        onCyclePlayMode={player.cyclePlayMode}
        onToggleFavorite={() => player.currentTrack && void playlists.toggleFavorite(player.currentTrack)}
        onOpenNowPlaying={() => {
          setNowPlayingTab('lyrics');
          setNowPlayingOpen(true);
        }}
        onOpenQueue={() => {
          setNowPlayingTab('queue');
          setNowPlayingOpen(true);
        }}
      />

      {/* 沉浸式歌词与队列层 */}
      <NowPlayingSheet
        isOpen={nowPlayingOpen}
        activeTab={nowPlayingTab}
        onChangeTab={setNowPlayingTab}
        onClose={() => setNowPlayingOpen(false)}
        currentTrack={player.currentTrack}
        isPlaying={player.isPlaying}
        positionMs={player.positionMs}
        lyrics={player.lyrics}
        lyricHint={player.lyricHint}
        queue={player.queue}
        queueIndex={player.queueIndex}
        isFavorite={player.currentTrack ? playlists.isFavorite(player.currentTrack.id) : false}
        palette={theme.palette}
        mode={theme.mode}
        onSelectPalette={theme.selectPalette}
        onToggleMode={theme.toggleMode}
        onToggleFavorite={() => player.currentTrack && void playlists.toggleFavorite(player.currentTrack)}
        onSeek={player.seekTo}
        onPlayQueueIndex={player.playQueueIndex}
        onRemoveFromQueue={player.removeFromQueue}
        onClearQueue={player.clearQueue}
      />

      {/* 歌单新建/编辑弹窗 */}
      <PlaylistModal
        isOpen={playlistModalOpen}
        editingPlaylist={editingPlaylist}
        onClose={() => setPlaylistModalOpen(false)}
        onSubmit={async (name, desc, accent) => {
          if (editingPlaylist) {
            await playlists.updatePlaylist(editingPlaylist.id, name, desc, accent);
          } else {
            const newId = await playlists.createPlaylist(name, desc, accent);
            if (newId) setActiveView({ type: 'playlist', playlistId: newId });
          }
        }}
      />

      {/* 平台登录 / Cookie 弹窗 */}
      <CookieAuthModal
        isOpen={authModalProvider !== null}
        provider={authModalProvider ?? online.provider}
        auth={online.auth}
        loginPending={online.loginPending}
        loginMessage={online.loginMessage}
        onClose={() => setAuthModalProvider(null)}
        onStartWebLogin={(p) => void online.startWebLogin(p)}
        onSaveCookie={online.saveCookie}
        onLogout={(p) => void online.logout(p)}
      />

      {/* 轻提示 Toast */}
      {toast && (
        <div className="pointer-events-none fixed left-1/2 top-5 z-[60] -translate-x-1/2 rounded-full border border-line bg-ink px-4 py-2 text-xs font-semibold text-canvas shadow-dock dark:border-line dark:bg-ink dark:text-canvas">
          {toast}
        </div>
      )}
    </div>
  );
};

export default App;
