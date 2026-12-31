#include "ui/theme/wallpaper.h"
#include "sidebar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "core/playlist/playlistmanager.h"
#include "data/metadata/locallibrarymanager.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/icons.h"

namespace {
class BrandMarkWidget : public QWidget
{
public:
    explicit BrandMarkWidget(QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(40, 40); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const ThemeColors &c = ThemeManager::instance().palette();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(c.primary);
        p.drawRoundedRect(QRectF(0, 0, 38, 38), 13, 13);
        p.setBrush(c.surface);
        p.drawEllipse(QPointF(19, 19), 8.5, 8.5);
        p.setPen(QPen(c.surface, 2.2));
        p.setBrush(c.clash);
        p.drawEllipse(QPointF(32, 32), 6.5, 6.5);
    }
};
} // namespace

SidebarWidget::SidebarWidget(LocalLibraryManager *library,
                             PlaylistManager *playlists,
                             QWidget *parent)
    : QWidget(parent)
    , m_library(library)
    , m_playlists(playlists)
{
    setFixedWidth(204);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 16, 12, 16);
    root->setSpacing(6);

    // 品牌区
    auto *brandRow = new QHBoxLayout();
    brandRow->setContentsMargins(6, 0, 6, 0);
    brandRow->setSpacing(10);
    m_brandLogo = new BrandMarkWidget(this);
    brandRow->addWidget(m_brandLogo);
    auto *bt = new QVBoxLayout();
    bt->setSpacing(1);
    m_brandTitle = new QLabel(QStringLiteral("Lele Pulse"), this);
    QFont tf = m_brandTitle->font();
    tf.setPixelSize(17);
    tf.setBold(true);
    m_brandTitle->setFont(tf);
    m_brandSub = new QLabel(QStringLiteral("乐乐声场"), this);
    bt->addWidget(m_brandTitle);
    bt->addWidget(m_brandSub);
    brandRow->addLayout(bt);
    root->addLayout(brandRow);
    root->addSpacing(14);

    // 主导航与系统歌单
    m_sysNavLayout = new QVBoxLayout();
    m_sysNavLayout->setSpacing(4);
    root->addLayout(m_sysNavLayout);

    root->addSpacing(12);
    auto *div = new QFrame(this);
    div->setFixedHeight(1);
    div->setObjectName(QStringLiteral("sidebarDivider"));
    root->addWidget(div);
    root->addSpacing(10);

    // 我的歌单标题
    auto *uh = new QHBoxLayout();
    m_userHeader = new QLabel(QStringLiteral("我的歌单"), this);
    m_userCount = new QLabel(QStringLiteral("0"), this);
    uh->setContentsMargins(10, 0, 10, 0);
    uh->addWidget(m_userHeader);
    uh->addStretch();
    uh->addWidget(m_userCount);
    root->addLayout(uh);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *listBox = new QWidget();
    m_userNavLayout = new QVBoxLayout(listBox);
    m_userNavLayout->setContentsMargins(0, 4, 0, 4);
    m_userNavLayout->setSpacing(4);
    m_userNavLayout->addStretch();
    scroll->setWidget(listBox);
    root->addWidget(scroll, 1);

    // 底部按钮
    m_newPlBtn = new QPushButton(QStringLiteral("  新建歌单"), this);
    m_newPlBtn->setObjectName(QStringLiteral("softPrimaryBtn"));
    m_newPlBtn->setCursor(Qt::PointingHandCursor);
    m_newPlBtn->setFixedHeight(38);
    connect(m_newPlBtn, &QPushButton::clicked, this, &SidebarWidget::newPlaylistRequested);
    root->addWidget(m_newPlBtn);

    m_importBtn = new QPushButton(QStringLiteral("  导入音乐文件夹"), this);
    m_importBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_importBtn->setCursor(Qt::PointingHandCursor);
    m_importBtn->setFixedHeight(38);
    connect(m_importBtn, &QPushButton::clicked, this, &SidebarWidget::importFolderRequested);
    root->addWidget(m_importBtn);

    connect(m_library, &LocalLibraryManager::libraryChanged, this, &SidebarWidget::refreshPlaylists);
    connect(m_playlists, &PlaylistManager::playlistsChanged, this, &SidebarWidget::refreshPlaylists);
    connect(m_playlists, &PlaylistManager::playlistContentChanged, this, [this](const QString &) {
        refreshPlaylists();
    });

    for (auto *btn : {m_newPlBtn, m_importBtn}) {
        btn->setToolTip(btn->text().trimmed());
        btn->setAccessibleName(btn->toolTip());
    }
    applyTheme();
}

void SidebarWidget::setCompact(bool compact)
{
    if (compact == m_compact) return;
    m_compact = compact;
    setFixedWidth(compact ? 76 : 204);
    for (auto *label : {m_brandTitle, m_brandSub, m_userHeader, m_userCount})
        label->setVisible(!compact);
    for (auto *btn : {m_newPlBtn, m_importBtn})
        btn->setText(compact ? QString() : QStringLiteral("  ") + btn->toolTip());
    refreshPlaylists();
}

void SidebarWidget::setActiveRoute(const QString &route)
{
    if (m_activeRoute == route) return;
    m_activeRoute = route;
    refreshPlaylists();
}

QPushButton *SidebarWidget::makeNavBtn(const QString &route,
                                       const QString &label,
                                       const QString &countText,
                                       const QColor &dotColor,
                                       bool isHeart,
                                       bool isLibrary,
                                       bool isDiscover,
                                       bool isClock)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const bool active = (m_activeRoute == route);

    auto *btn = new QPushButton();
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedHeight(40);
    btn->setAccessibleName(label);
    btn->setToolTip(label);
    btn->setCheckable(true);
    btn->setChecked(active);
    btn->setAutoExclusive(true);
    btn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; color: %2; border: none; border-radius: 10px; "
                       "text-align: left; padding: 0 12px; font-size: 13px; font-weight: %3; } "
                       "QPushButton:hover { background: %4; color: %5; } QPushButton:focus { border: 1px solid %5; }")
            .arg(active ? QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                              .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha())
                        : QStringLiteral("transparent"),
                 active ? c.primary.name() : c.muted.name(),
                 active ? QStringLiteral("700") : QStringLiteral("600"),
                 active ? QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                              .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha())
                        : c.surfaceAlt.name(),
                 active ? c.primary.name() : c.ink.name()));

    auto *h = new QHBoxLayout(btn);
    h->setContentsMargins(10, 0, 10, 0);
    h->setSpacing(10);

    if (m_compact) h->addStretch();
    if (isLibrary || isDiscover || isHeart || isClock) {
        auto *ic = new QLabel(btn);
        AppIcon icType = AppIcon::Library;
        QColor icCol = active ? c.primary : c.muted;
        if (isDiscover) icType = AppIcon::Discover;
        else if (isHeart) { icType = AppIcon::Heart; icCol = c.clash; }
        else if (isClock) icType = AppIcon::Clock;
        ic->setPixmap(Icons::pixmap(icType, icCol, 19));
        ic->setAttribute(Qt::WA_TransparentForMouseEvents);
        h->addWidget(ic);
    } else {
        auto *dot = new QLabel(btn);
        dot->setFixedSize(10, 10);
        dot->setStyleSheet(QStringLiteral("background: %1; border-radius: 5px;").arg(dotColor.name()));
        dot->setAttribute(Qt::WA_TransparentForMouseEvents);
        h->addWidget(dot);
    }

    connect(btn, &QPushButton::clicked, this, [this, route]() { emit routeSelected(route); });
    if (m_compact) {
        h->addStretch();
        return btn;
    }

    auto *text = new QLabel(btn);
    text->setTextFormat(Qt::PlainText);
    text->setStyleSheet(QStringLiteral("color: %1; font-size: 14px; font-weight: %2; background: transparent;")
                            .arg(active ? c.primary.name() : c.ink.name(),
                                 active ? QStringLiteral("700") : QStringLiteral("500")));
    text->setAttribute(Qt::WA_TransparentForMouseEvents);
    text->ensurePolished();
    const int countWidth = countText.isEmpty() ? 0 : btn->fontMetrics().horizontalAdvance(countText) + 12;
    text->setText(text->fontMetrics().elidedText(label, Qt::ElideRight, 118 - countWidth));
    h->addWidget(text, 1);

    if (!countText.isEmpty()) {
        auto *cnt = new QLabel(countText, btn);
        cnt->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; font-weight: 600; background: transparent;")
                               .arg(c.muted.name()));
        cnt->setAttribute(Qt::WA_TransparentForMouseEvents);
        h->addWidget(cnt);
    }
    return btn;
}

void SidebarWidget::refreshPlaylists()
{
    while (m_sysNavLayout->count() > 0) {
        QLayoutItem *it = m_sysNavLayout->takeAt(0);
        if (QWidget *w = it->widget()) {
            w->hide();
            w->deleteLater();
        }
        delete it;
    }
    while (m_userNavLayout->count() > 0) {
        QLayoutItem *it = m_userNavLayout->takeAt(0);
        if (QWidget *w = it->widget()) {
            w->hide();
            w->deleteLater();
        }
        delete it;
    }

    const ThemeColors &c = ThemeManager::instance().palette();
    m_sysNavLayout->addWidget(makeNavBtn(QStringLiteral("library"), QStringLiteral("本地曲库"),
                                         QString::number(m_library->tracks().size()),
                                         c.primary, false, true, false, false));
    m_sysNavLayout->addWidget(makeNavBtn(QStringLiteral("discover"), QStringLiteral("在线发现"),
                                         QString(), c.clash, false, false, true, false));

    if (const Playlist *fav = m_playlists->findPlaylist(PlaylistManager::kFavoritesId)) {
        m_sysNavLayout->addWidget(makeNavBtn(QStringLiteral("playlist:") + fav->id, fav->name,
                                             QString::number(fav->tracks.size()),
                                             c.clash, true, false, false, false));
    }
    if (const Playlist *recent = m_playlists->findPlaylist(PlaylistManager::kRecentId)) {
        m_sysNavLayout->addWidget(makeNavBtn(QStringLiteral("playlist:") + recent->id, recent->name,
                                             QString::number(recent->tracks.size()),
                                             c.muted, false, false, false, true));
    }

    const QVector<Playlist> userPls = m_playlists->userPlaylists();
    m_userCount->setText(QString::number(userPls.size()));
    if (userPls.isEmpty() && !m_compact) {
        auto *tip = new QLabel(QStringLiteral("还没有自建歌单"));
        tip->setWordWrap(true);
        tip->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; padding: 8px;").arg(c.muted.name()));
        m_userNavLayout->addWidget(tip);
    } else {
        for (const Playlist &pl : userPls) {
            const QColor dot = QColor::isValidColorName(pl.accentColorHex)
                                   ? QColor(pl.accentColorHex)
                                   : c.primary;
            m_userNavLayout->addWidget(makeNavBtn(QStringLiteral("playlist:") + pl.id,
                                                  pl.name,
                                                  QString::number(pl.tracks.size()),
                                                  dot));
        }
    }
    m_userNavLayout->addStretch();
}

void SidebarWidget::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    m_brandTitle->setStyleSheet(QStringLiteral("color: %1;").arg(c.ink.name()));
    m_brandSub->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; font-weight: 600;").arg(c.muted.name()));
    m_userHeader->setStyleSheet(QStringLiteral("color: %1; font-size: 12px; font-weight: 700;").arg(c.muted.name()));
    m_userCount->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; font-weight: 600;").arg(c.muted.name()));
    m_newPlBtn->setIcon(Icons::icon(AppIcon::Plus, c.primary, 15));
    m_importBtn->setIcon(Icons::icon(AppIcon::Folder, c.muted, 15));
    if (QWidget *div = findChild<QWidget *>(QStringLiteral("sidebarDivider"))) {
        div->setStyleSheet(QStringLiteral("background: rgba(%1,%2,%3,%4);")
                               .arg(c.border.red()).arg(c.border.green())
                               .arg(c.border.blue()).arg(c.border.alpha()));
    }
    m_brandLogo->update();
    refreshPlaylists();
    update();
}

void SidebarWidget::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    Wallpaper::glass(this, p, rect(), 0, 4);
    p.setPen(QPen(c.border, 1.0));
    p.drawLine(rect().topRight(), rect().bottomRight());
}
