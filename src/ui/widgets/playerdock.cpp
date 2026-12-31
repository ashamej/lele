#include "ui/theme/wallpaper.h"
#include "playerdock.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/playback/playbackcontroller.h"
#include "core/playlist/playlistmanager.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/covercache.h"
#include "ui/widgets/icons.h"
#include "utils/formatutils.h"

ClickableBarSlider::ClickableBarSlider(QWidget *parent)
    : QSlider(Qt::Horizontal, parent)
{
    setCursor(Qt::PointingHandCursor);
    setFixedHeight(18);
}

void ClickableBarSlider::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && maximum() > minimum()) {
        const qreal ratio = qBound<qreal>(0.0, event->position().x() / qMax(1, width()), 1.0);
        const int val = minimum() + int(ratio * (maximum() - minimum()));
        setValue(val);
        emit jumped(val);
    }
    QSlider::mousePressEvent(event);
}

void ClickableBarSlider::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal trackH = 4.5;
    const qreal cy = height() / 2.0;
    const qreal pad = 6.0;
    const qreal usable = qMax<qreal>(1.0, width() - pad * 2.0);
    const qreal ratio = maximum() > minimum()
                            ? qBound<qreal>(0.0, qreal(value() - minimum()) / (maximum() - minimum()), 1.0)
                            : 0.0;

    p.setPen(Qt::NoPen);
    p.setBrush(c.surfaceAlt);
    p.drawRoundedRect(QRectF(pad, cy - trackH / 2.0, usable, trackH), trackH / 2.0, trackH / 2.0);

    const qreal fillW = usable * ratio;
    p.setBrush(c.primary);
    p.drawRoundedRect(QRectF(pad, cy - trackH / 2.0, fillW, trackH), trackH / 2.0, trackH / 2.0);

    if (underMouse() || isSliderDown()) {
        p.setBrush(c.primary);
        p.setPen(QPen(c.surface, 2.0));
        p.drawEllipse(QPointF(pad + fillW, cy), 6.2, 6.2);
    }
}

PlayerDockWidget::PlayerDockWidget(PlaybackController *controller,
                                   PlaylistManager *playlists,
                                   CoverCache *covers,
                                   QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
    , m_playlists(playlists)
    , m_covers(covers)
{
    setFixedHeight(84);

    auto *h = new QHBoxLayout(this);
    h->setContentsMargins(18, 10, 18, 10);
    h->setSpacing(14);

    // 左侧曲目信息
    m_coverBtn = new QPushButton(this);
    m_coverBtn->setFixedSize(48, 48);
    m_coverBtn->setIconSize(QSize(48, 48));
    m_coverBtn->setCursor(Qt::PointingHandCursor);
    m_coverBtn->setStyleSheet(QStringLiteral("border: none; padding: 0; background: transparent;"));
    m_coverBtn->setToolTip(QStringLiteral("展开沉浸歌词页"));
    connect(m_coverBtn, &QPushButton::clicked, this, &PlayerDockWidget::openNowPlayingRequested);
    h->addWidget(m_coverBtn);

    auto *info = new QVBoxLayout();
    info->setSpacing(2);
    m_titleLabel = new QLabel(QStringLiteral("等待播放曲目"), this);
    m_artistLabel = new QLabel(QStringLiteral("从曲库或右侧搜索抽屉选择歌曲"), this);
    info->addWidget(m_titleLabel);
    info->addWidget(m_artistLabel);
    auto *infoBox = new QWidget(this);
    infoBox->setLayout(info);
    infoBox->setFixedWidth(185);
    h->addWidget(infoBox);

    m_favBtn = new QPushButton(this);
    m_favBtn->setObjectName(QStringLiteral("ghostBtn"));
    m_favBtn->setFixedSize(32, 32);
    m_favBtn->setCursor(Qt::PointingHandCursor);
    connect(m_favBtn, &QPushButton::clicked, this, [this]() {
        const Track cur = m_controller->currentTrack();
        if (cur.isValid()) m_playlists->toggleFavorite(cur);
    });
    h->addWidget(m_favBtn);

    // 中央控制 + 进度条
    auto *center = new QVBoxLayout();
    center->setSpacing(2);

    auto *btns = new QHBoxLayout();
    btns->setSpacing(10);
    btns->addStretch();

    m_modeBtn = new QPushButton(this);
    m_prevBtn = new QPushButton(this);
    m_playBtn = new QPushButton(this);
    m_nextBtn = new QPushButton(this);
    m_lyricBtn = new QPushButton(this);

    for (auto *b : {m_modeBtn, m_prevBtn, m_nextBtn, m_lyricBtn}) {
        b->setObjectName(QStringLiteral("ghostBtn"));
        b->setFixedSize(32, 32);
        b->setCursor(Qt::PointingHandCursor);
    }
    m_playBtn->setFixedSize(42, 42);
    m_playBtn->setCursor(Qt::PointingHandCursor);

    connect(m_modeBtn, &QPushButton::clicked, m_controller, &PlaybackController::cyclePlayMode);
    connect(m_prevBtn, &QPushButton::clicked, m_controller, &PlaybackController::previous);
    connect(m_playBtn, &QPushButton::clicked, m_controller, &PlaybackController::togglePlayPause);
    connect(m_nextBtn, &QPushButton::clicked, m_controller, &PlaybackController::next);
    connect(m_lyricBtn, &QPushButton::clicked, this, &PlayerDockWidget::openNowPlayingRequested);

    btns->addWidget(m_modeBtn);
    btns->addWidget(m_prevBtn);
    btns->addWidget(m_playBtn);
    btns->addWidget(m_nextBtn);
    btns->addWidget(m_lyricBtn);
    btns->addStretch();
    center->addLayout(btns);

    auto *progRow = new QHBoxLayout();
    progRow->setSpacing(8);
    m_posLabel = new QLabel(QStringLiteral("00:00"), this);
    m_posLabel->setFixedWidth(40);
    m_posLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_seekSlider = new ClickableBarSlider(this);
    m_seekSlider->setRange(0, 1000);
    m_durLabel = new QLabel(QStringLiteral("00:00"), this);
    m_durLabel->setFixedWidth(40);
    progRow->addWidget(m_posLabel);
    progRow->addWidget(m_seekSlider, 1);
    progRow->addWidget(m_durLabel);
    center->addLayout(progRow);

    h->addLayout(center, 1);

    // 右侧队列与音量
    m_queueBtn = new QPushButton(this);
    m_queueBtn->setObjectName(QStringLiteral("ghostBtn"));
    m_queueBtn->setFixedSize(32, 32);
    m_queueBtn->setCursor(Qt::PointingHandCursor);
    m_queueBtn->setToolTip(QStringLiteral("播放队列"));
    connect(m_queueBtn, &QPushButton::clicked, this, &PlayerDockWidget::openQueueRequested);
    h->addWidget(m_queueBtn);

    m_muteBtn = new QPushButton(this);
    m_muteBtn->setObjectName(QStringLiteral("ghostBtn"));
    m_muteBtn->setFixedSize(32, 32);
    m_muteBtn->setCursor(Qt::PointingHandCursor);
    connect(m_muteBtn, &QPushButton::clicked, m_controller, &PlaybackController::toggleMute);
    h->addWidget(m_muteBtn);

    m_volSlider = new ClickableBarSlider(this);
    m_volSlider->setRange(0, 100);
    m_volSlider->setValue(m_controller->volume());
    m_volSlider->setFixedWidth(88);
    connect(m_volSlider, &QSlider::valueChanged, m_controller, &PlaybackController::setVolume);
    h->addWidget(m_volSlider);

    connect(m_seekSlider, &QSlider::sliderPressed, this, [this]() { m_seeking = true; });
    connect(m_seekSlider, &QSlider::sliderReleased, this, [this]() {
        m_seeking = false;
        m_controller->seekTo(m_seekSlider->value());
    });
    connect(m_seekSlider, &ClickableBarSlider::jumped, this, [this](int val) {
        m_controller->seekTo(val);
    });

    connect(m_controller, &PlaybackController::currentTrackChanged, this, [this](const Track &) { refreshTrack(); });
    connect(m_controller, &PlaybackController::currentCoverChanged, this, [this](const QImage &, const QColor &) { refreshTrack(); });
    connect(m_controller, &PlaybackController::playbackStateChanged, this, [this](bool) { applyTheme(); });
    connect(m_controller, &PlaybackController::playModeChanged, this, [this](PlaybackController::PlayMode) { applyTheme(); });
    connect(m_controller, &PlaybackController::volumeChanged, this, [this](int pct, bool) {
        if (!m_volSlider->isSliderDown()) m_volSlider->setValue(pct);
        applyTheme();
    });
    connect(m_controller, &PlaybackController::positionChanged, this, [this](qint64 ms) {
        if (!m_seeking) m_seekSlider->setValue(int(ms));
        m_posLabel->setText(FormatUtils::formatDurationMs(ms));
    });
    connect(m_controller, &PlaybackController::durationChanged, this, [this](qint64 ms) {
        m_seekSlider->setMaximum(qMax(1, int(ms)));
        m_durLabel->setText(FormatUtils::formatDurationMs(ms));
    });
    connect(m_playlists, &PlaylistManager::favoritesChanged, this, [this](const QString &, bool) {
        applyTheme();
    });

    applyTheme();
    refreshTrack();
}

void PlayerDockWidget::refreshTrack()
{
    const Track cur = m_controller->currentTrack();
    if (cur.isValid()) {
        m_titleLabel->setText(cur.title);
        m_artistLabel->setText(cur.displayArtist());
        m_coverBtn->setIcon(QIcon(m_covers->coverFor(cur, 48, 12)));
        m_durLabel->setText(FormatUtils::formatDurationMs(m_controller->duration() > 0 ? m_controller->duration() : cur.durationMs));
        m_posLabel->setText(FormatUtils::formatDurationMs(m_controller->position()));
        m_seekSlider->setMaximum(qMax(1, int(m_controller->duration() > 0 ? m_controller->duration() : cur.durationMs)));
        m_seekSlider->setValue(int(m_controller->position()));
    } else {
        m_titleLabel->setText(QStringLiteral("等待播放曲目"));
        m_artistLabel->setText(QStringLiteral("从曲库或右侧搜索抽屉选择歌曲"));
        Track stub;
        stub.title = QStringLiteral("Lele Pulse");
        m_coverBtn->setIcon(QIcon(m_covers->coverFor(stub, 48, 12)));
    }
    applyTheme();
}

void PlayerDockWidget::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const Track cur = m_controller->currentTrack();
    const bool fav = cur.isValid() && m_playlists->isFavorite(cur.id);

    m_titleLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 13px; font-weight: 700;").arg(c.ink.name()));
    m_artistLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 11px;").arg(c.muted.name()));
    m_posLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; font-family: \"JetBrains Mono\", monospace;").arg(c.muted.name()));
    m_durLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; font-family: \"JetBrains Mono\", monospace;").arg(c.muted.name()));

    m_favBtn->setIcon(Icons::icon(fav ? AppIcon::HeartFilled : AppIcon::Heart, fav ? c.clash : c.muted, 17));
    m_favBtn->setVisible(cur.isValid());

    AppIcon modeIc = AppIcon::Repeat;
    QColor modeCol = c.muted;
    switch (m_controller->playMode()) {
    case PlaybackController::PlayMode::LoopAll: modeIc = AppIcon::Repeat; modeCol = c.primary; break;
    case PlaybackController::PlayMode::RepeatOne: modeIc = AppIcon::RepeatOne; modeCol = c.primary; break;
    case PlaybackController::PlayMode::Shuffle: modeIc = AppIcon::Shuffle; modeCol = c.clash; break;
    case PlaybackController::PlayMode::Sequential: modeIc = AppIcon::Repeat; modeCol = c.muted; break;
    }
    m_modeBtn->setIcon(Icons::icon(modeIc, modeCol, 16));
    m_prevBtn->setIcon(Icons::icon(AppIcon::Prev, c.ink, 17));
    m_nextBtn->setIcon(Icons::icon(AppIcon::Next, c.ink, 17));
    m_playBtn->setIcon(Icons::icon(m_controller->isPlaying() ? AppIcon::Pause : AppIcon::Play, c.onPrimary, 19));
    m_playBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; border: none; border-radius: 21px; } "
                       "QPushButton:hover { background: %2; }")
            .arg(c.primary.name(), c.primary.lighter(108).name()));
    m_lyricBtn->setIcon(Icons::icon(AppIcon::Lyrics, c.muted, 16));
    m_queueBtn->setIcon(Icons::icon(AppIcon::Queue, c.muted, 17));
    const bool muted = m_controller->isMuted() || m_controller->volume() == 0;
    m_muteBtn->setIcon(Icons::icon(muted ? AppIcon::Mute : AppIcon::Volume, muted ? c.clash : c.muted, 17));

    m_seekSlider->update();
    m_volSlider->update();
    update();
}

void PlayerDockWidget::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
    p.setPen(QPen(c.border, 1.0));
    Wallpaper::glass(this, p, r, 20, 15);
}
