#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class PlaylistManager;
class PlaybackController;
class CoverCache;
class TrackListWidget;

class PlaylistPage : public QWidget
{
    Q_OBJECT

public:
    explicit PlaylistPage(PlaylistManager *playlists,
                          PlaybackController *controller,
                          CoverCache *covers,
                          QWidget *parent = nullptr);

    void setPlaylistId(const QString &playlistId);
    void applyTheme();
    void refresh();

signals:
    void editPlaylistRequested(const QString &playlistId);
    void playlistDeleted();

private:
    PlaylistManager *m_playlists = nullptr;
    PlaybackController *m_controller = nullptr;
    CoverCache *m_covers = nullptr;
    QString m_playlistId;

    QWidget *m_headerCard = nullptr;
    QLabel *m_colorBlock = nullptr;
    QLabel *m_typeBadge = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_descLabel = nullptr;
    QLabel *m_statLabel = nullptr;
    QPushButton *m_playBtn = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_delBtn = nullptr;
    TrackListWidget *m_list = nullptr;
};
