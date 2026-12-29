#include "librarypage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "core/playback/playbackcontroller.h"
#include "core/playlist/playlistmanager.h"
#include "data/metadata/locallibrarymanager.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/covercache.h"
#include "ui/widgets/icons.h"
#include "ui/widgets/trackviews.h"
#include "utils/formatutils.h"

namespace {
class HeroSurfaceWidget : public QWidget
{
public:
    explicit HeroSurfaceWidget(QWidget *parent = nullptr) : QWidget(parent) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        const ThemeColors &c = ThemeManager::instance().palette();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(c.border, 1.0));
        p.setBrush(c.surface);
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 24.0, 24.0);

        p.save();
        p.setClipRect(rect().adjusted(1, 1, -1, -1));
        p.setPen(Qt::NoPen);
        p.setBrush(c.clashSoft);
        p.drawEllipse(QPointF(width() - 40, 12), 86, 86);
        p.restore();
    }
};
} // namespace

LibraryPage::LibraryPage(LocalLibraryManager *library,
                         PlaylistManager *playlists,
                         PlaybackController *controller,
                         CoverCache *covers,
                         QWidget *parent)
    : QWidget(parent)
    , m_library(library)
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
    lay->setContentsMargins(24, 22, 24, 118);
    lay->setSpacing(20);

    // 非对称撞色 Hero 卡
    m_heroCard = new HeroSurfaceWidget(body);
    auto *hl = new QHBoxLayout(m_heroCard);
    hl->setContentsMargins(26, 24, 26, 24);
    hl->setSpacing(24);

    m_heroCover = new QLabel(m_heroCard);
    m_heroCover->setFixedSize(142, 142);
    hl->addWidget(m_heroCover);

    auto *meta = new QVBoxLayout();
    meta->setSpacing(8);
    m_heroBadge = new QLabel(QStringLiteral("本地无损工作台"), m_heroCard);
    m_heroBadge->setFixedHeight(24);
    auto *bWrap = new QHBoxLayout();
    bWrap->addWidget(m_heroBadge);
    bWrap->addStretch();
    meta->addLayout(bWrap);

    m_heroTitle = new QLabel(QStringLiteral("本地曲库"), m_heroCard);
    QFont tf = m_heroTitle->font();
    tf.setPixelSize(30);
    tf.setBold(true);
    m_heroTitle->setFont(tf);
    meta->addWidget(m_heroTitle);

    m_heroDesc = new QLabel(QStringLiteral("本地音频自动解析封面与 .lrc 歌词，数据保存在本机。"), m_heroCard);
    m_heroDesc->setWordWrap(true);
    meta->addWidget(m_heroDesc);

    m_heroStats = new QLabel(m_heroCard);
    meta->addWidget(m_heroStats);

    auto *btns = new QHBoxLayout();
    btns->setSpacing(10);
    m_playAllBtn = new QPushButton(QStringLiteral(" 播放全部"), m_heroCard);
    m_playAllBtn->setObjectName(QStringLiteral("primaryBtn"));
    m_playAllBtn->setCursor(Qt::PointingHandCursor);
    connect(m_playAllBtn, &QPushButton::clicked, this, [this]() {
        if (!m_library->tracks().isEmpty()) m_controller->playTrackList(m_library->tracks(), 0);
    });

    m_importFolderBtn = new QPushButton(QStringLiteral(" 导入文件夹"), m_heroCard);
    m_importFolderBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_importFolderBtn->setCursor(Qt::PointingHandCursor);
    connect(m_importFolderBtn, &QPushButton::clicked, this, &LibraryPage::importFolderRequested);

    m_importFilesBtn = new QPushButton(QStringLiteral(" 添加文件"), m_heroCard);
    m_importFilesBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_importFilesBtn->setCursor(Qt::PointingHandCursor);
    connect(m_importFilesBtn, &QPushButton::clicked, this, &LibraryPage::importFilesRequested);

    m_rescanBtn = new QPushButton(m_heroCard);
    m_rescanBtn->setObjectName(QStringLiteral("secondaryBtn"));
    m_rescanBtn->setFixedSize(38, 38);
    m_rescanBtn->setCursor(Qt::PointingHandCursor);
    m_rescanBtn->setToolTip(QStringLiteral("重新扫描已添加目录"));
    connect(m_rescanBtn, &QPushButton::clicked, m_library, &LocalLibraryManager::rescanAll);

    btns->addWidget(m_playAllBtn);
    btns->addWidget(m_importFolderBtn);
    btns->addWidget(m_importFilesBtn);
    btns->addWidget(m_rescanBtn);
    btns->addStretch();
    meta->addLayout(btns);
    hl->addLayout(meta, 1);

    lay->addWidget(m_heroCard);

    m_listView = new TrackListWidget(m_controller, m_playlists, m_covers, body);
    m_listView->setOptions(false, true,
                           QStringLiteral("曲库还是空的"),
                           QStringLiteral("点击上方「导入文件夹」或「添加文件」，支持 MP3 / FLAC / WAV / M4A / AAC / OGG / OPUS。"));
    connect(m_listView, &TrackListWidget::deleteRequested, this, [this](int, const Track &t) {
        m_library->removeTrack(t.id);
    });
    lay->addWidget(m_listView);

    m_gridView = new TrackGridWidget(m_controller, m_playlists, m_covers, body);
    m_gridView->hide();
    lay->addWidget(m_gridView);
    lay->addStretch();

    scroll->setWidget(body);
    outer->addWidget(scroll);

    connect(m_library, &LocalLibraryManager::libraryChanged, this, &LibraryPage::refresh);
    connect(m_controller, &PlaybackController::currentTrackChanged, this, [this](const Track &) { refresh(); });
    connect(m_playlists, &PlaylistManager::favoritesChanged, this, [this](const QString &, bool) { refresh(); });
    connect(m_covers, &CoverCache::coverLoaded, this, [this](const QString &) { refresh(); });

    applyTheme();
}

void LibraryPage::setGridMode(bool grid)
{
    m_gridMode = grid;
    m_listView->setVisible(!grid || m_library->tracks().isEmpty());
    m_gridView->setVisible(grid && !m_library->tracks().isEmpty());
}

void LibraryPage::refresh()
{
    const QVector<Track> tracks = m_library->tracks();
    const qint64 sec = m_library->totalDurationSec();
    m_heroStats->setText(QStringLiteral("%1 首曲目  ·  总时长 %2")
                             .arg(tracks.size())
                             .arg(FormatUtils::formatDurationMs(sec * 1000)));
    m_playAllBtn->setEnabled(!tracks.isEmpty());
    m_listView->setTracks(tracks);
    m_gridView->setTracks(tracks);
    setGridMode(m_gridMode);
}

void LibraryPage::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    Track heroStub;
    heroStub.title = QStringLiteral("Lele Library Hero");
    heroStub.artist = QStringLiteral("Mint");
    m_heroCover->setPixmap(m_covers->coverFor(heroStub, 142, 22));

    const QString pSoft = QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                              .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha());
    m_heroBadge->setStyleSheet(
        QStringLiteral("background: %1; color: %2; border-radius: 12px; padding: 0 12px; font-size: 11px; font-weight: 700;")
            .arg(pSoft, c.primary.name()));
    m_heroTitle->setStyleSheet(QStringLiteral("color: %1;").arg(c.ink.name()));
    m_heroDesc->setStyleSheet(QStringLiteral("color: %1; font-size: 13px;").arg(c.muted.name()));
    m_heroStats->setStyleSheet(QStringLiteral("color: %1; font-size: 12px; font-weight: 700; font-family: \"JetBrains Mono\", monospace;").arg(c.ink.name()));
    m_playAllBtn->setIcon(Icons::icon(AppIcon::Play, c.onPrimary, 15));
    m_importFolderBtn->setIcon(Icons::icon(AppIcon::Folder, c.clash, 15));
    m_importFilesBtn->setIcon(Icons::icon(AppIcon::File, c.primary, 15));
    m_rescanBtn->setIcon(Icons::icon(AppIcon::Refresh, c.muted, 16));

    m_heroCard->update();
    refresh();
}
