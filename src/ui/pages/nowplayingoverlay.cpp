#include "ui/theme/wallpaper.h"
#include "nowplayingoverlay.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "core/playback/playbackcontroller.h"
#include "core/playlist/playlistmanager.h"
#include "ui/widgets/covercache.h"
#include "ui/widgets/icons.h"
#include "ui/widgets/searchdrawer.h"
#include "ui/widgets/topbar.h"
#include "utils/formatutils.h"

// ======================== LyricStageCanvas ========================

LyricStageCanvas::LyricStageCanvas(QWidget *parent)
    : QWidget(parent)
{
    setCursor(Qt::PointingHandCursor);
}

void LyricStageCanvas::setLyrics(const QVector<LyricLine> &lines, const QString &hint)
{
    m_lines = lines;
    m_hint = hint;
    m_activeIdx = -1;
    m_scrollOffset = 0.0;
    m_userScrolling = false;
    update();
}

void LyricStageCanvas::setPositionMs(qint64 ms)
{
    int found = -1;
    for (int i = 0; i < m_lines.size(); ++i) {
        if (ms >= m_lines[i].timeMs) found = i;
        else break;
    }
    if (found != m_activeIdx) {
        m_activeIdx = found;
        if (!m_userScrolling)
            m_scrollOffset = 0.0;
        update();
    }
}

void LyricStageCanvas::wheelEvent(QWheelEvent *event)
{
    m_userScrolling = true;
    m_scrollOffset += event->angleDelta().y() * 0.6;
    m_scrollOffset = qBound<qreal>(-420.0, m_scrollOffset, 420.0);
    update();
}

void LyricStageCanvas::mousePressEvent(QMouseEvent *event)
{
    for (int i = 0; i < m_lineRects.size() && i < m_lines.size(); ++i) {
        if (m_lineRects[i].contains(event->position())) {
            m_userScrolling = false;
            m_scrollOffset = 0.0;
            emit seekRequested(m_lines[i].timeMs);
            return;
        }
    }
}

void LyricStageCanvas::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    m_lineRects.clear();
    if (m_lines.isEmpty()) {
        p.setPen(c.muted);
        QFont f = font();
        f.setPixelSize(15);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, m_hint.isEmpty() ? QStringLiteral("暂无同步歌词") : m_hint);
        return;
    }

    const int anchorIdx = m_activeIdx >= 0 ? m_activeIdx : 0;
    const qreal rowH = 54.0;
    const qreal centerY = height() * 0.44 + m_scrollOffset;

    m_lineRects.resize(m_lines.size());
    for (int i = 0; i < m_lines.size(); ++i) {
        const qreal y = centerY + (i - anchorIdx) * rowH - rowH / 2.0;
        const QRectF lr(8, y, width() - 16, rowH);
        m_lineRects[i] = lr;
        if (y + rowH < -20 || y > height() + 20)
            continue;

        const bool isActive = (i == m_activeIdx);
        const qreal dist = qAbs(i - anchorIdx);
        const qreal alpha = isActive ? 1.0 : qBound<qreal>(0.22, 0.78 - dist * 0.14, 0.78);

        if (isActive) {
            p.setPen(Qt::NoPen);
            p.setBrush(c.primary);
            p.drawEllipse(QPointF(16, lr.center().y()), 5.0, 5.0);
        }

        QFont f = font();
        f.setPixelSize(isActive ? 23 : 16);
        f.setBold(isActive);
        p.setFont(f);

        QColor tc = isActive ? c.ink : c.muted;
        tc.setAlphaF(alpha);
        p.setPen(tc);
        p.drawText(lr.adjusted(26, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, m_lines[i].text);
    }
}

// ======================== VinylArtworkCard ========================

VinylArtworkCard::VinylArtworkCard(CoverCache *covers, QWidget *parent)
    : QWidget(parent)
    , m_covers(covers)
{
    setFixedSize(348, 286);
    m_spinTimer = new QTimer(this);
    m_spinTimer->setInterval(33);
    connect(m_spinTimer, &QTimer::timeout, this, [this]() {
        m_angle = std::fmod(m_angle + 0.55, 360.0);
        update();
    });
}

void VinylArtworkCard::setTrack(const Track &track, bool playing)
{
    m_track = track;
    m_playing = playing;
    if (playing && isVisible()) {
        if (!m_spinTimer->isActive()) m_spinTimer->start();
    } else {
        m_spinTimer->stop();
    }
    update();
}

void VinylArtworkCard::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 顶部撞色装饰方块与亮黄圆点
    p.setPen(Qt::NoPen);
    p.setBrush(c.clash);
    p.drawRoundedRect(QRectF(14, 14, 18, 18), 5, 5);
    p.setBrush(c.highlight);
    p.drawEllipse(QPointF(width() - 28, 28), 20, 20);

    // 黑胶唱片盘露角
    const QPointF vinylCenter(222, height() / 2.0 + 4);
    const qreal vinylR = 104.0;
    p.save();
    p.translate(vinylCenter);
    p.rotate(m_angle);
    p.setBrush(c.vinyl);
    p.setPen(QPen(c.surface, 3.0));
    p.drawEllipse(QPointF(0, 0), vinylR, vinylR);
    p.setPen(QPen(QColor(255, 255, 255, 26), 1.0));
    p.drawEllipse(QPointF(0, 0), vinylR * 0.78, vinylR * 0.78);
    p.drawEllipse(QPointF(0, 0), vinylR * 0.58, vinylR * 0.58);
    p.setBrush(c.clash);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(0, 0), 22, 22);
    p.setBrush(c.surface);
    p.drawEllipse(QPointF(0, 0), 6, 6);
    p.restore();

    // 大尺寸圆角封面
    const int covSize = 232;
    const QPixmap cov = m_covers->coverFor(m_track, covSize, 24);
    p.drawPixmap(QRect(26, (height() - covSize) / 2 + 4, covSize, covSize), cov);
}

// ======================== NowPlayingOverlay ========================

NowPlayingOverlay::NowPlayingOverlay(PlaybackController *controller,
                                     PlaylistManager *playlists,
                                     CoverCache *covers,
                                     QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
    , m_playlists(playlists)
    , m_covers(covers)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 顶栏
    auto *top = new QWidget(this);
    top->setFixedHeight(68);
    auto *tl = new QHBoxLayout(top);
    tl->setContentsMargins(24, 0, 24, 0);
    tl->setSpacing(12);

    m_backBtn = new QPushButton(top);
    m_backBtn->setFixedSize(38, 38);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    m_backBtn->setToolTip(QStringLiteral("收起沉浸播放页"));
    connect(m_backBtn, &QPushButton::clicked, this, &NowPlayingOverlay::closeRequested);
    tl->addWidget(m_backBtn);

    m_statusPill = new QLabel(QStringLiteral("●  正在播放"), top);
    tl->addWidget(m_statusPill);
    tl->addStretch();

    m_dotsBox = new QWidget(top);
    auto *db = new QHBoxLayout(m_dotsBox);
    db->setContentsMargins(8, 4, 8, 4);
    db->setSpacing(4);
    for (ClashPalette pid : ThemeManager::allPalettes()) {
        auto *dot = new PaletteDotButton(pid, m_dotsBox);
        connect(dot, &PaletteDotButton::selected, this, &NowPlayingOverlay::paletteSwitchRequested);
        db->addWidget(dot);
    }
    tl->addWidget(m_dotsBox);

    m_darkBtn = new QPushButton(top);
    m_darkBtn->setFixedSize(38, 38);
    m_darkBtn->setCursor(Qt::PointingHandCursor);
    connect(m_darkBtn, &QPushButton::clicked, this, [this]() {
        emit darkToggleRequested(m_darkBtn->mapToGlobal(m_darkBtn->rect().center()));
    });
    tl->addWidget(m_darkBtn);
    root->addWidget(top);

    // 双栏舞台
    auto *stage = new QHBoxLayout();
    stage->setContentsMargins(42, 24, 42, 108);
    stage->setSpacing(44);

    // 左舞台卡片
    auto *leftCard = new QWidget(this);
    leftCard->setObjectName(QStringLiteral("npLeftCard"));
    leftCard->setFixedWidth(388);
    auto *ll = new QVBoxLayout(leftCard);
    ll->setContentsMargins(20, 20, 20, 22);
    ll->setSpacing(10);

    m_artworkCard = new VinylArtworkCard(m_covers, leftCard);
    ll->addWidget(m_artworkCard, 0, Qt::AlignHCenter);

    auto *bw = new QHBoxLayout();
    m_sourceBadge = new QLabel(QStringLiteral("本地无损"), leftCard);
    bw->addWidget(m_sourceBadge);
    bw->addStretch();
    ll->addLayout(bw);

    auto *metaRow = new QHBoxLayout();
    auto *titles = new QVBoxLayout();
    titles->setSpacing(3);
    m_titleLabel = new QLabel(QStringLiteral("尚未播放歌曲"), leftCard);
    QFont tf = m_titleLabel->font();
    tf.setPixelSize(22);
    tf.setBold(true);
    m_titleLabel->setFont(tf);
    m_artistLabel = new QLabel(QStringLiteral("选择一首曲目开启沉浸聆听"), leftCard);
    titles->addWidget(m_titleLabel);
    titles->addWidget(m_artistLabel);
    metaRow->addLayout(titles, 1);

    m_favBtn = new QPushButton(leftCard);
    m_favBtn->setFixedSize(40, 40);
    m_favBtn->setCursor(Qt::PointingHandCursor);
    connect(m_favBtn, &QPushButton::clicked, this, [this]() {
        const Track cur = m_controller->currentTrack();
        if (cur.isValid()) m_playlists->toggleFavorite(cur);
    });
    metaRow->addWidget(m_favBtn);
    ll->addLayout(metaRow);

    m_importLrcBtn = new QPushButton(QStringLiteral("导入外部 .lrc 歌词"), leftCard);
    m_importLrcBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_importLrcBtn->setCursor(Qt::PointingHandCursor);
    connect(m_importLrcBtn, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择歌词文件"), QString(),
                                                          QStringLiteral("LRC 歌词 (*.lrc);;所有文件 (*.*)"));
        if (!path.isEmpty()) m_controller->loadExternalLyricFile(path);
    });
    ll->addWidget(m_importLrcBtn);

    stage->addWidget(leftCard, 0, Qt::AlignVCenter);

    // 右舞台：滑动分段开关 + 同步歌词 / 播放队列
    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(14);
    auto *rh = new QHBoxLayout();
    m_tabSwitch = new DualModeSwitch(this);
    m_tabSwitch->setLabels(QStringLiteral("同步歌词"), QStringLiteral("播放队列"));
    m_tabSwitch->setFixedWidth(220);
    m_tabSwitch->setCurrentIndex(0, false);
    rh->addWidget(m_tabSwitch);
    rh->addStretch();

    m_hintLabel = new QLabel(QStringLiteral("点击任意歌词行跳转对应时间点"), this);
    rh->addWidget(m_hintLabel);

    m_clearQueueBtn = new QPushButton(QStringLiteral(" 清空队列"), this);
    m_clearQueueBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_clearQueueBtn->setCursor(Qt::PointingHandCursor);
    m_clearQueueBtn->hide();
    connect(m_clearQueueBtn, &QPushButton::clicked, m_controller, &PlaybackController::clearQueue);
    rh->addWidget(m_clearQueueBtn);
    rightCol->addLayout(rh);

    m_lyricCanvas = new LyricStageCanvas(this);
    connect(m_lyricCanvas, &LyricStageCanvas::seekRequested, m_controller, &PlaybackController::seekTo);
    rightCol->addWidget(m_lyricCanvas, 1);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *qc = new QWidget();
    m_queueLayout = new QVBoxLayout(qc);
    m_queueLayout->setContentsMargins(0, 4, 4, 16);
    m_queueLayout->setSpacing(8);
    scroll->setWidget(qc);
    m_queueScroll = scroll;
    m_queueScroll->hide();
    rightCol->addWidget(m_queueScroll, 1);

    stage->addLayout(rightCol, 1);
    root->addLayout(stage, 1);

    connect(m_tabSwitch, &DualModeSwitch::indexChanged, this, [this](int idx) {
        m_lyricCanvas->setVisible(idx == 0);
        m_hintLabel->setVisible(idx == 0);
        m_queueScroll->setVisible(idx == 1);
        m_clearQueueBtn->setVisible(idx == 1 && !m_controller->queue().isEmpty());
        if (idx == 1) rebuildQueue();
    });

    connect(m_controller, &PlaybackController::currentTrackChanged, this, [this](const Track &) { refreshState(); });
    connect(m_controller, &PlaybackController::playbackStateChanged, this, [this](bool) { refreshState(); });
    connect(m_controller, &PlaybackController::positionChanged, m_lyricCanvas, &LyricStageCanvas::setPositionMs);
    connect(m_controller, &PlaybackController::lyricsChanged, this, [this](const QVector<LyricLine> &lines, const QString &hint) {
        m_lyricCanvas->setLyrics(lines, hint);
    });
    connect(m_controller, &PlaybackController::queueChanged, this, &NowPlayingOverlay::rebuildQueue);
    connect(m_playlists, &PlaylistManager::favoritesChanged, this, [this](const QString &, bool) { applyTheme(); });

    applyTheme();
    refreshState();
}

void NowPlayingOverlay::setActiveTab(int index)
{
    m_tabSwitch->setCurrentIndex(index, true);
}

void NowPlayingOverlay::refreshState()
{
    const Track cur = m_controller->currentTrack();
    m_artworkCard->setTrack(cur, m_controller->isPlaying());
    if (cur.isValid()) {
        m_titleLabel->setText(cur.title);
        m_artistLabel->setText(cur.subtitle());
        m_sourceBadge->setText(cur.isLocal()
                                   ? QStringLiteral("本地 · %1").arg(QFileInfo(cur.filePath).suffix().toUpper())
                                   : QStringLiteral("在线 · %1").arg(cur.providerKey == QLatin1String("netease") ? QStringLiteral("网易云")
                                                                     : cur.providerKey == QLatin1String("qq") ? QStringLiteral("QQ 音乐")
                                                                     : QStringLiteral("酷我")));
    } else {
        m_titleLabel->setText(QStringLiteral("尚未播放歌曲"));
        m_artistLabel->setText(QStringLiteral("选择一首曲目开启沉浸聆听"));
        m_sourceBadge->setText(QStringLiteral("等待播放"));
    }
    m_lyricCanvas->setLyrics(m_controller->lyrics(), m_controller->lyricHint());
    m_lyricCanvas->setPositionMs(m_controller->position());
    rebuildQueue();
    applyTheme();
}

void NowPlayingOverlay::rebuildQueue()
{
    while (m_queueLayout->count() > 0) {
        QLayoutItem *it = m_queueLayout->takeAt(0);
        if (QWidget *w = it->widget()) w->deleteLater();
        delete it;
    }

    const ThemeColors &c = ThemeManager::instance().palette();
    const QVector<Track> queue = m_controller->queue();
    const int curIdx = m_controller->queueIndex();
    m_tabSwitch->setLabels(QStringLiteral("同步歌词"), QStringLiteral("播放队列 (%1)").arg(queue.size()));
    m_clearQueueBtn->setVisible(m_tabSwitch->currentIndex() == 1 && !queue.isEmpty());

    if (queue.isEmpty()) {
        auto *empty = new QLabel(QStringLiteral("当前播放队列为空"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setStyleSheet(QStringLiteral("color: %1; padding: 48px; font-size: 14px;").arg(c.muted.name()));
        m_queueLayout->addWidget(empty);
        m_queueLayout->addStretch();
        return;
    }

    const QString pSoft = QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                              .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha());
    const QString bStr = QStringLiteral("rgba(%1,%2,%3,%4)")
                             .arg(c.border.red()).arg(c.border.green())
                             .arg(c.border.blue()).arg(c.border.alpha());

    for (int i = 0; i < queue.size(); ++i) {
        const Track &t = queue.at(i);
        const bool active = (i == curIdx);
        auto *row = new QWidget();
        row->setFixedHeight(60);
        row->setStyleSheet(QStringLiteral("background: %1; border: 1px solid %2; border-radius: 14px;")
                               .arg(active ? pSoft : c.surface.name(),
                                    active ? c.primary.name() : bStr));
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(12, 6, 12, 6);
        h->setSpacing(10);

        auto *cov = new QLabel(row);
        cov->setFixedSize(40, 40);
        cov->setPixmap(m_covers->coverFor(t, 40, 10));
        cov->setStyleSheet(QStringLiteral("border: none;"));
        h->addWidget(cov);

        auto *info = new QPushButton(row);
        info->setCursor(Qt::PointingHandCursor);
        info->setStyleSheet(QStringLiteral("border: none; background: transparent; text-align: left;"));
        auto *il = new QVBoxLayout(info);
        il->setContentsMargins(0, 0, 0, 0);
        il->setSpacing(2);
        auto *tl = new QLabel(t.title, info);
        tl->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 700; color: %1; border: none;")
                              .arg(active ? c.primary.name() : c.ink.name()));
        auto *al = new QLabel(t.displayArtist(), info);
        al->setStyleSheet(QStringLiteral("font-size: 11px; color: %1; border: none;").arg(c.muted.name()));
        il->addWidget(tl);
        il->addWidget(al);
        connect(info, &QPushButton::clicked, this, [this, i]() { m_controller->playQueueIndex(i); });
        h->addWidget(info, 1);

        auto *dur = new QLabel(FormatUtils::formatDurationMs(t.durationMs), row);
        dur->setStyleSheet(QStringLiteral("color: %1; font-family: \"JetBrains Mono\", monospace; font-size: 11px; border: none;").arg(c.muted.name()));
        h->addWidget(dur);

        auto *rm = new QPushButton(row);
        rm->setObjectName(QStringLiteral("ghostBtn"));
        rm->setFixedSize(28, 28);
        rm->setIcon(Icons::icon(AppIcon::Trash, c.muted, 14));
        connect(rm, &QPushButton::clicked, this, [this, i]() { m_controller->removeFromQueue(i); });
        h->addWidget(rm);

        m_queueLayout->addWidget(row);
    }
    m_queueLayout->addStretch();
}

void NowPlayingOverlay::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const QString bStr = QStringLiteral("rgba(%1,%2,%3,%4)")
                             .arg(c.border.red()).arg(c.border.green())
                             .arg(c.border.blue()).arg(c.border.alpha());
    const QString pSoft = QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                              .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha());

    m_backBtn->setIcon(Icons::icon(AppIcon::ChevronDown, c.ink, 19));
    m_backBtn->setStyleSheet(QStringLiteral("QPushButton { background: %1; border: 1px solid %2; border-radius: 19px; }").arg(Wallpaper::tint(), bStr));
    m_statusPill->setStyleSheet(
        QStringLiteral("background: %1; border: 1px solid %2; border-radius: 14px; padding: 6px 14px; font-size: 12px; font-weight: 700; color: %3;")
            .arg(Wallpaper::tint(), bStr, c.primary.name()));
    m_dotsBox->setStyleSheet(QStringLiteral("background: %1; border: 1px solid %2; border-radius: 18px;").arg(Wallpaper::tint(), bStr));
    m_darkBtn->setIcon(Icons::icon(c.dark ? AppIcon::Sun : AppIcon::Moon, c.ink, 17));
    m_darkBtn->setStyleSheet(QStringLiteral("QPushButton { background: %1; border: 1px solid %2; border-radius: 19px; }").arg(Wallpaper::tint(), bStr));

    if (QWidget *lc = findChild<QWidget *>(QStringLiteral("npLeftCard"))) {
        lc->setStyleSheet(QStringLiteral("QWidget#npLeftCard { background: %1; border: 1px solid %2; border-radius: 26px; }").arg(Wallpaper::tint(), bStr));
    }
    m_sourceBadge->setStyleSheet(QStringLiteral("background: %1; color: %2; border-radius: 10px; padding: 3px 10px; font-size: 11px; font-weight: 700; border: none;").arg(pSoft, c.primary.name()));
    m_titleLabel->setStyleSheet(QStringLiteral("color: %1; border: none;").arg(c.ink.name()));
    m_artistLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 13px; border: none;").arg(c.muted.name()));
    m_hintLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(c.muted.name()));
    m_clearQueueBtn->setIcon(Icons::icon(AppIcon::Trash, c.muted, 14));

    const Track cur = m_controller->currentTrack();
    const bool fav = cur.isValid() && m_playlists->isFavorite(cur.id);
    m_favBtn->setIcon(Icons::icon(fav ? AppIcon::HeartFilled : AppIcon::Heart, fav ? c.clash : c.muted, 18));
    m_favBtn->setStyleSheet(QStringLiteral("QPushButton { background: %1; border: 1px solid %2; border-radius: 14px; }").arg(c.surfaceAlt.name(), bStr));

    m_tabSwitch->setAccentColors(c.primary, c.onPrimary, c.primary, c.onPrimary);
    for (auto *dot : m_dotsBox->findChildren<PaletteDotButton *>())
        dot->update();
    m_artworkCard->update();
    m_lyricCanvas->update();
    update();
}

void NowPlayingOverlay::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    Wallpaper::glass(this, p, rect(), 0, -8);
}
