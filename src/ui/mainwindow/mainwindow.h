#pragma once

#include <QMainWindow>

#include "ui/theme/thememanager.h"

class QNetworkAccessManager;
class QStackedWidget;
class QVariantAnimation;
class QLabel;
class LocalLibraryManager;
class PlaylistManager;
class PlaybackController;
class CoverCache;
class SidebarWidget;
class TopBarWidget;
class PlayerDockWidget;
class SearchSlideDrawer;
class LibraryPage;
class DiscoverPage;
class PlaylistPage;
class NowPlayingOverlay;
class RippleTransitionOverlay;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void runUiVerification(const QString &outDir);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void setupShortcuts();
    void layoutFloatingLayers();
    void showRoute(const QString &route);
    void navigateTo(const QString &route);
    void switchThemeWithRipple(bool toggleDark, ClashPalette targetPalette, const QPoint &globalOrigin);
    void applyThemeAll();
    void openPlaylistDialog(const QString &editingId = QString());
    void importFolder();
    void importFiles();
    void setNowPlayingOpen(bool open, bool animated = true);
    void showToast(const QString &text);

    QNetworkAccessManager *m_nam = nullptr;
    LocalLibraryManager *m_library = nullptr;
    PlaylistManager *m_playlists = nullptr;
    PlaybackController *m_controller = nullptr;
    CoverCache *m_covers = nullptr;

    QWidget *m_centerHost = nullptr;
    SidebarWidget *m_sidebar = nullptr;
    TopBarWidget *m_topBar = nullptr;
    QStackedWidget *m_pages = nullptr;
    LibraryPage *m_libraryPage = nullptr;
    DiscoverPage *m_discoverPage = nullptr;
    PlaylistPage *m_playlistPage = nullptr;

    SearchSlideDrawer *m_drawer = nullptr;
    PlayerDockWidget *m_dock = nullptr;
    NowPlayingOverlay *m_nowPlaying = nullptr;
    RippleTransitionOverlay *m_ripple = nullptr;
    QLabel *m_toast = nullptr;

    qreal m_npProgress = 0.0;
    bool m_npOpen = false;
    QVariantAnimation *m_npAnim = nullptr;
    QStringList m_backHistory;
    QStringList m_forwardHistory;
    QString m_currentRoute = QStringLiteral("library");
};
