#include "ui/theme/wallpaper.h"
#include "trackviews.h"

#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <functional>

#include "core/playback/playbackcontroller.h"
#include "core/playlist/playlistmanager.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/covercache.h"
#include "ui/widgets/icons.h"
#include "utils/formatutils.h"

namespace {
QString sourceBadge(const Track &t)
{
    if (t.isOnline()) {
        if (t.providerKey == QLatin1String("netease")) return QStringLiteral("网易云");
        if (t.providerKey == QLatin1String("qq")) return QStringLiteral("QQ 音乐");
        if (t.providerKey == QLatin1String("kuwo")) return QStringLiteral("酷我");
        return QStringLiteral("在线");
    }
    const QString ext = QFileInfo(t.filePath).suffix().toUpper();
    return ext.isEmpty() ? QStringLiteral("本地") : ext.left(5);
}

class ClickableTitleBox : public QWidget
{
public:
    std::function<void()> onClick;
    explicit ClickableTitleBox(QWidget *parent = nullptr) : QWidget(parent)
    {
        setCursor(Qt::PointingHandCursor);
    }

protected:
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton && onClick)
            onClick();
    }
};

class CardBox : public QWidget
{
public:
    explicit CardBox(bool highlight = false, QWidget *parent = nullptr)
        : QWidget(parent), m_highlight(highlight) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        const ThemeColors &c = ThemeManager::instance().palette();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF box = QRectF(rect()).adjusted(.5, .5, -.5, -.5);
        Wallpaper::glass(this, p, box, 20, 6);
        if (m_highlight) {
            p.setPen(c.primary);
            p.setBrush(c.primarySoft);
            p.drawRoundedRect(box, 20, 20);
        }
    }

private:
    bool m_highlight = false;
};
} // namespace

// ======================== TrackListWidget ========================

TrackListWidget::TrackListWidget(PlaybackController *controller,
                                 PlaylistManager *playlists,
                                 CoverCache *covers,
                                 QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
    , m_playlists(playlists)
    , m_covers(covers)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);
}

void TrackListWidget::setTracks(const QVector<Track> &tracks)
{
    m_tracks = tracks;
    rebuild();
}

void TrackListWidget::setOptions(bool allowReorder, bool allowDelete,
                                 const QString &emptyTitle, const QString &emptyHint)
{
    m_allowReorder = allowReorder;
    m_allowDelete = allowDelete;
    m_emptyTitle = emptyTitle;
    m_emptyHint = emptyHint;
}

void TrackListWidget::rebuild()
{
    while (m_layout->count() > 0) {
        QLayoutItem *it = m_layout->takeAt(0);
        if (QWidget *w = it->widget()) w->deleteLater();
        delete it;
    }

    const ThemeColors &c = ThemeManager::instance().palette();
    const QString bStr = QStringLiteral("rgba(%1,%2,%3,%4)")
                             .arg(c.border.red()).arg(c.border.green())
                             .arg(c.border.blue()).arg(c.border.alpha());

    if (m_tracks.isEmpty()) {
        auto *empty = new CardBox(false, this);
        auto *el = new QVBoxLayout(empty);
        el->setContentsMargins(28, 44, 28, 44);
        el->setSpacing(8);
        auto *ic = new QLabel(empty);
        ic->setAlignment(Qt::AlignCenter);
        ic->setPixmap(Icons::pixmap(AppIcon::Folder, c.primary, 32));
        auto *t = new QLabel(m_emptyTitle, empty);
        t->setAlignment(Qt::AlignCenter);
        t->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700; color: %1;").arg(c.ink.name()));
        auto *h = new QLabel(m_emptyHint, empty);
        h->setAlignment(Qt::AlignCenter);
        h->setWordWrap(true);
        h->setStyleSheet(QStringLiteral("font-size: 13px; color: %1;").arg(c.muted.name()));
        el->addWidget(ic);
        el->addWidget(t);
        el->addWidget(h);
        m_layout->addWidget(empty);
        return;
    }

    auto *table = new CardBox(false, this);
    auto *tl = new QVBoxLayout(table);
    tl->setContentsMargins(0, 0, 0, 0);
    tl->setSpacing(0);

    // 表头
    auto *hdr = new QWidget(table);
    hdr->setFixedHeight(40);
    hdr->setStyleSheet(QStringLiteral("border-bottom: 1px solid %1;").arg(bStr));
    auto *hh = new QHBoxLayout(hdr);
    hh->setContentsMargins(20, 0, 20, 0);
    hh->setSpacing(12);
    auto makeCol = [&](const QString &text, int w = -1, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter) {
        auto *l = new QLabel(text, hdr);
        l->setAlignment(align);
        l->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 700; color: %1; border: none;").arg(c.muted.name()));
        if (w > 0) l->setFixedWidth(w);
        return l;
    };
    hh->addWidget(makeCol(QStringLiteral("#"), 30));
    hh->addWidget(makeCol(QStringLiteral("标题与歌手")), 1);
    hh->addWidget(makeCol(QStringLiteral("专辑"), 104));
    hh->addWidget(makeCol(QStringLiteral("来源"), 58, Qt::AlignCenter));
    hh->addWidget(makeCol(QStringLiteral("时长"), 48, Qt::AlignRight | Qt::AlignVCenter));
    hh->addWidget(makeCol(QStringLiteral("操作"), m_allowReorder ? 148 : 98, Qt::AlignRight | Qt::AlignVCenter));
    tl->addWidget(hdr);

    for (int i = 0; i < m_tracks.size(); ++i)
        tl->addWidget(makeRow(m_tracks.at(i), i));

    m_layout->addWidget(table);
}

QWidget *TrackListWidget::makeRow(const Track &track, int idx)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const bool active = m_controller->currentTrack().id == track.id && !track.id.isEmpty();
    const bool fav = m_playlists->isFavorite(track.id);
    const QString bStr = QStringLiteral("rgba(%1,%2,%3,%4)")
                             .arg(c.border.red()).arg(c.border.green())
                             .arg(c.border.blue()).arg(c.border.alpha());

    auto *row = new QWidget();
    row->setFixedHeight(62);
    row->setObjectName(QStringLiteral("trackRow"));
    const QString pSoft = QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                              .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha());
    row->setStyleSheet(
        QStringLiteral("QWidget#trackRow { background: %1; border-bottom: 1px solid %2; } "
                       "QWidget#trackRow:hover { background: %3; }")
            .arg(active ? pSoft : QStringLiteral("transparent"),
                 idx == m_tracks.size() - 1 ? QStringLiteral("transparent") : bStr,
                 active ? pSoft : c.surfaceAlt.name()));

    auto *h = new QHBoxLayout(row);
    h->setContentsMargins(20, 0, 20, 0);
    h->setSpacing(12);

    auto *idxBtn = new QPushButton(active ? QString() : QStringLiteral("%1").arg(idx + 1, 2, 10, QLatin1Char('0')), row);
    idxBtn->setFixedSize(30, 30);
    idxBtn->setCursor(Qt::PointingHandCursor);
    idxBtn->setStyleSheet(QStringLiteral("border: none; background: transparent; color: %1; "
                                         "font-family: \"JetBrains Mono\", monospace; font-size: 12px;")
                              .arg(active ? c.primary.name() : c.muted.name()));
    if (active)
        idxBtn->setIcon(Icons::icon(AppIcon::Play, c.primary, 15));
    connect(idxBtn, &QPushButton::clicked, this, [this, idx]() {
        m_controller->playTrackList(m_tracks, idx);
    });
    h->addWidget(idxBtn);

    auto *titleWrap = new ClickableTitleBox(row);
    titleWrap->setMinimumHeight(44);
    titleWrap->onClick = [this, idx]() { m_controller->playTrackList(m_tracks, idx); };
    auto *tw = new QHBoxLayout(titleWrap);
    tw->setContentsMargins(0, 0, 0, 0);
    tw->setSpacing(12);
    auto *coverLbl = new QLabel(titleWrap);
    coverLbl->setFixedSize(42, 42);
    coverLbl->setPixmap(m_covers->coverFor(track, 42, 10));
    coverLbl->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    coverLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    tw->addWidget(coverLbl, 0, Qt::AlignVCenter);

    auto *meta = new QVBoxLayout();
    meta->setContentsMargins(0, 2, 0, 2);
    meta->setSpacing(3);
    auto *tLbl = new QLabel(track.title, titleWrap);
    tLbl->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 700; color: %1; background: transparent; border: none;")
                            .arg(active ? c.primary.name() : c.ink.name()));
    tLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *aLbl = new QLabel(track.displayArtist(), titleWrap);
    aLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: %1; background: transparent; border: none;").arg(c.muted.name()));
    aLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    meta->addWidget(tLbl);
    meta->addWidget(aLbl);
    tw->addLayout(meta, 1);
    h->addWidget(titleWrap, 1);

    auto *alb = new QLabel(track.displayAlbum(), row);
    alb->setFixedWidth(104);
    alb->setStyleSheet(QStringLiteral("font-size: 12px; color: %1; background: transparent; border: none;").arg(c.muted.name()));
    h->addWidget(alb);

    auto *badgeWrap = new QWidget(row);
    badgeWrap->setFixedWidth(58);
    badgeWrap->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    auto *bwl = new QHBoxLayout(badgeWrap);
    bwl->setContentsMargins(0, 0, 0, 0);
    auto *badge = new QLabel(sourceBadge(track), badgeWrap);
    badge->setFixedHeight(22);
    badge->setAlignment(Qt::AlignCenter);
    const QString cSoft = QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.clashSoft.red()).arg(c.clashSoft.green())
                              .arg(c.clashSoft.blue()).arg(c.clashSoft.alpha());
    badge->setStyleSheet(
        QStringLiteral("background: %1; color: %2; border-radius: 11px; padding: 0 10px; "
                       "font-size: 10px; font-weight: 700; border: none;")
            .arg(track.isOnline() ? cSoft : c.surfaceAlt.name(),
                 track.isOnline() ? c.clash.name() : c.muted.name()));
    bwl->addStretch();
    bwl->addWidget(badge);
    bwl->addStretch();
    h->addWidget(badgeWrap);

    auto *dur = new QLabel(FormatUtils::formatDurationMs(track.durationMs), row);
    dur->setFixedWidth(48);
    dur->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    dur->setStyleSheet(QStringLiteral("font-family: \"JetBrains Mono\", monospace; font-size: 11px; "
                                      "color: %1; background: transparent; border: none;").arg(c.muted.name()));
    h->addWidget(dur);

    // 操作按钮区
    auto *ops = new QWidget(row);
    ops->setFixedWidth(m_allowReorder ? 148 : 98);
    ops->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    auto *ol = new QHBoxLayout(ops);
    ol->setContentsMargins(0, 0, 0, 0);
    ol->setSpacing(2);
    ol->addStretch();

    auto *favBtn = new QPushButton(ops);
    favBtn->setObjectName(QStringLiteral("ghostBtn"));
    favBtn->setFixedSize(28, 28);
    favBtn->setCursor(Qt::PointingHandCursor);
    favBtn->setIcon(Icons::icon(fav ? AppIcon::HeartFilled : AppIcon::Heart, fav ? c.clash : c.muted, 15));
    connect(favBtn, &QPushButton::clicked, this, [this, track]() { m_playlists->toggleFavorite(track); });
    ol->addWidget(favBtn);

    auto *plBtn = new QPushButton(ops);
    plBtn->setObjectName(QStringLiteral("ghostBtn"));
    plBtn->setFixedSize(28, 28);
    plBtn->setCursor(Qt::PointingHandCursor);
    plBtn->setToolTip(QStringLiteral("加入歌单 / 下一首"));
    plBtn->setIcon(Icons::icon(AppIcon::Queue, c.muted, 15));
    connect(plBtn, &QPushButton::clicked, this, [this, plBtn, track]() {
        QMenu menu(plBtn);
        QAction *nextAct = menu.addAction(QStringLiteral("设为下一首播放"));
        connect(nextAct, &QAction::triggered, this, [this, track]() { m_controller->enqueueNext(track); });
        const QVector<Playlist> upls = m_playlists->userPlaylists();
        if (!upls.isEmpty()) {
            menu.addSeparator();
            for (const Playlist &pl : upls) {
                QAction *a = menu.addAction(QStringLiteral("加入歌单：%1").arg(pl.name));
                connect(a, &QAction::triggered, this, [this, pid = pl.id, track]() {
                    m_playlists->addTrack(pid, track);
                });
            }
        }
        menu.exec(plBtn->mapToGlobal(QPoint(0, plBtn->height())));
    });
    ol->addWidget(plBtn);

    if (m_allowReorder) {
        auto *upBtn = new QPushButton(ops);
        upBtn->setObjectName(QStringLiteral("ghostBtn"));
        upBtn->setFixedSize(24, 28);
        upBtn->setEnabled(idx > 0);
        upBtn->setIcon(Icons::icon(AppIcon::ArrowUp, c.muted, 13));
        connect(upBtn, &QPushButton::clicked, this, [this, idx]() { emit moveRequested(idx, idx - 1); });
        ol->addWidget(upBtn);

        auto *dnBtn = new QPushButton(ops);
        dnBtn->setObjectName(QStringLiteral("ghostBtn"));
        dnBtn->setFixedSize(24, 28);
        dnBtn->setEnabled(idx < m_tracks.size() - 1);
        dnBtn->setIcon(Icons::icon(AppIcon::ArrowDown, c.muted, 13));
        connect(dnBtn, &QPushButton::clicked, this, [this, idx]() { emit moveRequested(idx, idx + 1); });
        ol->addWidget(dnBtn);
    }

    if (m_allowDelete) {
        auto *delBtn = new QPushButton(ops);
        delBtn->setObjectName(QStringLiteral("ghostBtn"));
        delBtn->setFixedSize(28, 28);
        delBtn->setCursor(Qt::PointingHandCursor);
        delBtn->setToolTip(QStringLiteral("移除"));
        delBtn->setIcon(Icons::icon(AppIcon::Trash, c.muted, 14));
        connect(delBtn, &QPushButton::clicked, this, [this, idx, track]() { emit deleteRequested(idx, track); });
        ol->addWidget(delBtn);
    }

    h->addWidget(ops);
    return row;
}

// ======================== TrackGridWidget ========================

TrackGridWidget::TrackGridWidget(PlaybackController *controller,
                                 PlaylistManager *playlists,
                                 CoverCache *covers,
                                 QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
    , m_playlists(playlists)
    , m_covers(covers)
{
    m_grid = new QGridLayout(this);
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setSpacing(14);
}

void TrackGridWidget::setTracks(const QVector<Track> &tracks)
{
    m_tracks = tracks;
    rebuild();
}

void TrackGridWidget::rebuild()
{
    while (m_grid->count() > 0) {
        QLayoutItem *it = m_grid->takeAt(0);
        if (QWidget *w = it->widget()) w->deleteLater();
        delete it;
    }
    const int cols = 4;
    for (int i = 0; i < m_tracks.size(); ++i)
        m_grid->addWidget(makeCard(m_tracks.at(i), i), i / cols, i % cols);
    for (int c = 0; c < cols; ++c)
        m_grid->setColumnStretch(c, 1);
}

QWidget *TrackGridWidget::makeCard(const Track &track, int idx)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const bool active = m_controller->currentTrack().id == track.id && !track.id.isEmpty();
    const bool fav = m_playlists->isFavorite(track.id);

    auto *card = new CardBox(active, this);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->setSpacing(8);

    auto *coverBtn = new QPushButton(card);
    coverBtn->setFixedSize(144, 144);
    coverBtn->setIconSize(QSize(144, 144));
    coverBtn->setIcon(QIcon(m_covers->coverFor(track, 144, 14)));
    coverBtn->setCursor(Qt::PointingHandCursor);
    coverBtn->setStyleSheet(QStringLiteral("border: none; padding: 0; background: transparent;"));
    connect(coverBtn, &QPushButton::clicked, this, [this, idx]() { m_controller->playTrackList(m_tracks, idx); });
    lay->addWidget(coverBtn, 0, Qt::AlignHCenter);

    auto *row = new QHBoxLayout();
    auto *info = new QVBoxLayout();
    info->setSpacing(2);
    auto *t = new QLabel(track.title, card);
    t->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 700; color: %1;")
                         .arg(active ? c.primary.name() : c.ink.name()));
    auto *a = new QLabel(track.displayArtist(), card);
    a->setStyleSheet(QStringLiteral("font-size: 11px; color: %1;").arg(c.muted.name()));
    info->addWidget(t);
    info->addWidget(a);
    row->addLayout(info, 1);

    auto *fb = new QPushButton(card);
    fb->setObjectName(QStringLiteral("ghostBtn"));
    fb->setFixedSize(28, 28);
    fb->setIcon(Icons::icon(fav ? AppIcon::HeartFilled : AppIcon::Heart, fav ? c.clash : c.muted, 15));
    connect(fb, &QPushButton::clicked, this, [this, track]() { m_playlists->toggleFavorite(track); });
    row->addWidget(fb);
    lay->addLayout(row);

    return card;
}
