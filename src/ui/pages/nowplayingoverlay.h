#pragma once

#include <QPoint>
#include <QWidget>

#include "core/lyrics/lyricparser.h"
#include "data/metadata/track.h"
#include "ui/theme/thememanager.h"

class QLabel;
class QPushButton;
class QTimer;
class QVBoxLayout;
class DualModeSwitch;
class PlaybackController;
class PlaylistManager;
class CoverCache;

// 自绘平滑同步歌词画布（点击任意行直接跳转进度）
class LyricStageCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit LyricStageCanvas(QWidget *parent = nullptr);

    void setLyrics(const QVector<LyricLine> &lines, const QString &hint);
    void setPositionMs(qint64 ms);

signals:
    void seekRequested(qint64 ms);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QVector<LyricLine> m_lines;
    QString m_hint = QStringLiteral("播放曲目后自动同步歌词");
    int m_activeIdx = -1;
    qreal m_scrollOffset = 0.0;
    bool m_userScrolling = false;
    QVector<QRectF> m_lineRects;
};

// 左舞台：几何撞色卡片 + 旋转黑胶圆盘露角 + 大尺寸封面
class VinylArtworkCard : public QWidget
{
    Q_OBJECT

public:
    explicit VinylArtworkCard(CoverCache *covers, QWidget *parent = nullptr);

    void setTrack(const Track &track, bool playing);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    CoverCache *m_covers = nullptr;
    Track m_track;
    bool m_playing = false;
    qreal m_angle = 0.0;
    QTimer *m_spinTimer = nullptr;
};

// 从底部滑出的沉浸式歌词与播放队列浮层
class NowPlayingOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit NowPlayingOverlay(PlaybackController *controller,
                               PlaylistManager *playlists,
                               CoverCache *covers,
                               QWidget *parent = nullptr);

    void setActiveTab(int index); // 0 = 歌词, 1 = 队列
    void applyTheme();
    void refreshState();

signals:
    void closeRequested();
    void paletteSwitchRequested(ClashPalette id, const QPoint &globalOrigin);
    void darkToggleRequested(const QPoint &globalOrigin);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void rebuildQueue();

    PlaybackController *m_controller = nullptr;
    PlaylistManager *m_playlists = nullptr;
    CoverCache *m_covers = nullptr;

    QPushButton *m_backBtn = nullptr;
    QLabel *m_statusPill = nullptr;
    QWidget *m_dotsBox = nullptr;
    QPushButton *m_darkBtn = nullptr;

    VinylArtworkCard *m_artworkCard = nullptr;
    QLabel *m_sourceBadge = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_artistLabel = nullptr;
    QPushButton *m_favBtn = nullptr;
    QPushButton *m_importLrcBtn = nullptr;

    DualModeSwitch *m_tabSwitch = nullptr;
    QLabel *m_hintLabel = nullptr;
    QPushButton *m_clearQueueBtn = nullptr;
    LyricStageCanvas *m_lyricCanvas = nullptr;
    QWidget *m_queueScroll = nullptr;
    QVBoxLayout *m_queueLayout = nullptr;
};
