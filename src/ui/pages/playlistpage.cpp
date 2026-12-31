#include "ui/theme/wallpaper.h"
#include "playlistpage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "core/playback/playbackcontroller.h"
#include "core/playlist/playlistmanager.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/covercache.h"
#include "ui/widgets/icons.h"
#include "ui/widgets/trackviews.h"
#include "utils/formatutils.h"

PlaylistPage::PlaylistPage(PlaylistManager *playlists,
                           PlaybackController *controller,
                           CoverCache *covers,
                           QWidget *parent)
    : QWidget(parent)
    , m_playlists(playlists)
    , m_controller(controller)
    , m_covers(covers)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *body = new QWidget();
    auto *lay = new QVBoxLayout(body);
    lay->setContentsMargins(24, 22, 24, 10);
    lay->setSpacing(20);

    m_headerCard = new QWidget(body);
    auto *hl = new QHBoxLayout(m_headerCard);
    hl->setContentsMargins(24, 22, 24, 22);
    hl->setSpacing(22);

    m_colorBlock = new QLabel(m_headerCard);
    m_colorBlock->setFixedSize(124, 124);
    m_colorBlock->setAlignment(Qt::AlignCenter);
    hl->addWidget(m_colorBlock);

    auto *info = new QVBoxLayout();
    info->setSpacing(6);
    m_typeBadge = new QLabel(m_headerCard);
    auto *bw = new QHBoxLayout();
    bw->addWidget(m_typeBadge);
    bw->addStretch();
    info->addLayout(bw);

    m_titleLabel = new QLabel(m_headerCard);
    QFont tf = m_titleLabel->font();
    tf.setPixelSize(28);
    tf.setBold(true);
    m_titleLabel->setFont(tf);
    info->addWidget(m_titleLabel);

    m_descLabel = new QLabel(m_headerCard);
    m_descLabel->setWordWrap(true);
    info->addWidget(m_descLabel);

    m_statLabel = new QLabel(m_headerCard);
    info->addWidget(m_statLabel);

    auto *btns = new QHBoxLayout();
    btns->setSpacing(10);
    m_playBtn = new QPushButton(QStringLiteral(" 播放歌单"), m_headerCard);
    m_playBtn->setObjectName(QStringLiteral("primaryBtn"));
    m_playBtn->setCursor(Qt::PointingHandCursor);
    connect(m_playBtn, &QPushButton::clicked, this, [this]() {
        if (const Playlist *pl = m_playlists->findPlaylist(m_playlistId)) {
            if (!pl->tracks.isEmpty()) m_controller->playTrackList(pl->tracks, 0);
        }
    });

    m_editBtn = new QPushButton(QStringLiteral(" 编辑"), m_headerCard);
    m_editBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_editBtn->setCursor(Qt::PointingHandCursor);
    connect(m_editBtn, &QPushButton::clicked, this, [this]() { emit editPlaylistRequested(m_playlistId); });

    m_delBtn = new QPushButton(QStringLiteral(" 删除"), m_headerCard);
    m_delBtn->setObjectName(QStringLiteral("clashSoftBtn"));
    m_delBtn->setCursor(Qt::PointingHandCursor);
    connect(m_delBtn, &QPushButton::clicked, this, [this]() {
        if (QMessageBox::question(this, QStringLiteral("删除歌单"),
                                  QStringLiteral("确定删除这个自定义歌单吗？")) == QMessageBox::Yes) {
            if (m_playlists->deletePlaylist(m_playlistId))
                emit playlistDeleted();
        }
    });

    btns->addWidget(m_playBtn);
    btns->addWidget(m_editBtn);
    btns->addWidget(m_delBtn);
    btns->addStretch();
    info->addLayout(btns);
    hl->addLayout(info, 1);

    lay->addWidget(m_headerCard);

    m_list = new TrackListWidget(m_controller, m_playlists, m_covers, body);
    m_list->setOptions(true, true,
                       QStringLiteral("歌单还是空的"),
                       QStringLiteral("在本地曲库或右侧在线搜索抽屉中点击红心或加入歌单即可收录。"));
    connect(m_list, &TrackListWidget::moveRequested, this, [this](int from, int to) {
        m_playlists->moveTrack(m_playlistId, from, to);
    });
    connect(m_list, &TrackListWidget::deleteRequested, this, [this](int idx, const Track &) {
        m_playlists->removeTrackAt(m_playlistId, idx);
    });
    lay->addWidget(m_list);
    lay->addStretch();

    scroll->setWidget(body);
    outer->addWidget(scroll);

    connect(m_playlists, &PlaylistManager::playlistsChanged, this, &PlaylistPage::refresh);
    connect(m_playlists, &PlaylistManager::playlistContentChanged, this, [this](const QString &id) {
        if (id == m_playlistId) refresh();
    });
    connect(m_controller, &PlaybackController::currentTrackChanged, this, [this](const Track &) { refresh(); });
    connect(m_playlists, &PlaylistManager::favoritesChanged, this, [this](const QString &, bool) { refresh(); });
}

void PlaylistPage::setPlaylistId(const QString &playlistId)
{
    m_playlistId = playlistId;
    refresh();
}

void PlaylistPage::refresh()
{
    const Playlist *pl = m_playlists->findPlaylist(m_playlistId);
    if (!pl)
        return;

    const ThemeColors &c = ThemeManager::instance().palette();
    const QColor block = QColor::isValidColorName(pl->accentColorHex) ? QColor(pl->accentColorHex) : c.primary;
    m_colorBlock->setText(QString::number(pl->tracks.size()));
    m_colorBlock->setStyleSheet(
        QStringLiteral("background: %1; color: #FFFFFF; border-radius: 22px; font-size: 34px; font-weight: 800; "
                       "font-family: \"JetBrains Mono\", monospace;").arg(block.name()));
    m_typeBadge->setText(pl->isSystem ? QStringLiteral("系统精选歌单") : QStringLiteral("自定义撞色歌单"));
    m_titleLabel->setText(pl->name);
    m_descLabel->setText(pl->description);
    m_descLabel->setVisible(!pl->description.isEmpty());
    m_statLabel->setText(QStringLiteral("%1 首曲目  ·  %2")
                             .arg(pl->tracks.size())
                             .arg(FormatUtils::formatDurationMs(pl->totalDurationSec() * 1000)));
    m_playBtn->setEnabled(!pl->tracks.isEmpty());
    m_editBtn->setVisible(!pl->isSystem);
    m_delBtn->setVisible(!pl->isSystem);
    m_list->setTracks(pl->tracks);
    applyTheme();
}

void PlaylistPage::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const QString bStr = QStringLiteral("rgba(%1,%2,%3,%4)")
                             .arg(c.border.red()).arg(c.border.green())
                             .arg(c.border.blue()).arg(c.border.alpha());
    m_headerCard->setStyleSheet(
        QStringLiteral("background: %1; border: 1px solid %2; border-radius: 24px;").arg(Wallpaper::tint(), bStr));
    m_typeBadge->setStyleSheet(
        QStringLiteral("background: %1; color: %2; border-radius: 10px; padding: 3px 10px; font-size: 11px; font-weight: 700; border: none;")
            .arg(c.surfaceAlt.name(), c.muted.name()));
    m_titleLabel->setStyleSheet(QStringLiteral("color: %1; border: none;").arg(c.ink.name()));
    m_descLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 13px; border: none;").arg(c.muted.name()));
    m_statLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 12px; font-weight: 600; border: none;").arg(c.muted.name()));
    m_playBtn->setIcon(Icons::icon(AppIcon::Play, c.onPrimary, 15));
    m_editBtn->setIcon(Icons::icon(AppIcon::Edit, c.ink, 14));
    m_delBtn->setIcon(Icons::icon(AppIcon::Trash, c.clash, 14));
}
