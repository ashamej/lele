#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class LocalLibraryManager;
class PlaylistManager;
class PlaybackController;
class CoverCache;
class TrackListWidget;
class TrackGridWidget;

class LibraryPage : public QWidget
{
    Q_OBJECT

public:
    explicit LibraryPage(LocalLibraryManager *library,
                         PlaylistManager *playlists,
                         PlaybackController *controller,
                         CoverCache *covers,
                         QWidget *parent = nullptr);

    void setGridMode(bool grid);
    void applyTheme();
    void refresh();

signals:
    void importFolderRequested();
    void importFilesRequested();

private:
    LocalLibraryManager *m_library = nullptr;
    PlaylistManager *m_playlists = nullptr;
    PlaybackController *m_controller = nullptr;
    CoverCache *m_covers = nullptr;

    QWidget *m_heroCard = nullptr;
    QLabel *m_heroCover = nullptr;
    QLabel *m_heroBadge = nullptr;
    QLabel *m_heroTitle = nullptr;
    QLabel *m_heroDesc = nullptr;
    QLabel *m_heroStats = nullptr;
    QPushButton *m_playAllBtn = nullptr;
    QPushButton *m_importFolderBtn = nullptr;
    QPushButton *m_importFilesBtn = nullptr;
    QPushButton *m_rescanBtn = nullptr;

    TrackListWidget *m_listView = nullptr;
    TrackGridWidget *m_gridView = nullptr;
    bool m_gridMode = false;
};
