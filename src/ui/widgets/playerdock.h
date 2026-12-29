#pragma once

#include <QSlider>
#include <QWidget>

#include "data/metadata/track.h"

class QLabel;
class QPushButton;
class CoverCache;
class PlaybackController;
class PlaylistManager;

// 支持任意位置单击直接跳转的精致进度滑块
class ClickableBarSlider : public QSlider
{
    Q_OBJECT

public:
    explicit ClickableBarSlider(QWidget *parent = nullptr);

signals:
    void jumped(int value);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
};

class PlayerDockWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PlayerDockWidget(PlaybackController *controller,
                              PlaylistManager *playlists,
                              CoverCache *covers,
                              QWidget *parent = nullptr);

    void applyTheme();
    void refreshTrack();

signals:
    void openNowPlayingRequested();
    void openQueueRequested();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    PlaybackController *m_controller = nullptr;
    PlaylistManager *m_playlists = nullptr;
    CoverCache *m_covers = nullptr;

    QPushButton *m_coverBtn = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_artistLabel = nullptr;
    QPushButton *m_favBtn = nullptr;

    QPushButton *m_modeBtn = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_playBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;
    QPushButton *m_lyricBtn = nullptr;

    QLabel *m_posLabel = nullptr;
    QLabel *m_durLabel = nullptr;
    ClickableBarSlider *m_seekSlider = nullptr;
    bool m_seeking = false;

    QPushButton *m_queueBtn = nullptr;
    QPushButton *m_muteBtn = nullptr;
    ClickableBarSlider *m_volSlider = nullptr;
};
