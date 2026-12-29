#pragma once

#include <QWidget>
#include "data/metadata/track.h"

class CoverCache;
class PlaylistManager;
class PlaybackController;
class QVBoxLayout;
class QGridLayout;

class TrackListWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TrackListWidget(PlaybackController *controller,
                             PlaylistManager *playlists,
                             CoverCache *covers,
                             QWidget *parent = nullptr);

    void setTracks(const QVector<Track> &tracks);
    void setOptions(bool allowReorder, bool allowDelete, const QString &emptyTitle, const QString &emptyHint);
    void rebuild();

signals:
    void moveRequested(int fromIndex, int toIndex);
    void deleteRequested(int index, const Track &track);

private:
    QWidget *makeRow(const Track &track, int idx);

    PlaybackController *m_controller = nullptr;
    PlaylistManager *m_playlists = nullptr;
    CoverCache *m_covers = nullptr;
    QVBoxLayout *m_layout = nullptr;
    QVector<Track> m_tracks;
    bool m_allowReorder = false;
    bool m_allowDelete = false;
    QString m_emptyTitle = QStringLiteral("这里暂时还没有曲目");
    QString m_emptyHint = QStringLiteral("点击上方导入本地文件夹，或打开右侧抽屉搜索在线音乐。");
};

class TrackGridWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TrackGridWidget(PlaybackController *controller,
                             PlaylistManager *playlists,
                             CoverCache *covers,
                             QWidget *parent = nullptr);

    void setTracks(const QVector<Track> &tracks);
    void rebuild();

private:
    QWidget *makeCard(const Track &track, int idx);

    PlaybackController *m_controller = nullptr;
    PlaylistManager *m_playlists = nullptr;
    CoverCache *m_covers = nullptr;
    QGridLayout *m_grid = nullptr;
    QVector<Track> m_tracks;
};
