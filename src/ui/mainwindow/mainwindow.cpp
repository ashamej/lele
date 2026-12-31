#include "ui/theme/wallpaper.h"
#include "mainwindow.h"

#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QCheckBox>
#include <QSlider>
#include <QDialog>
#include <QDir>
#include <QEasingCurve>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "core/playback/playbackcontroller.h"
#include "core/playlist/playlistmanager.h"
#include "data/metadata/locallibrarymanager.h"
#include "data/metadata/localmetadatareader.h"
#include "ui/pages/discoverpage.h"
#include "ui/pages/librarypage.h"
#include "ui/pages/nowplayingoverlay.h"
#include "ui/pages/playlistpage.h"
#include "ui/widgets/covercache.h"
#include "ui/widgets/playerdock.h"
#include "ui/widgets/rippleoverlay.h"
#include "ui/widgets/searchdrawer.h"
#include "ui/widgets/sidebar.h"
#include "ui/widgets/topbar.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    ThemeManager::instance().loadFromSettings();

    setWindowTitle(QStringLiteral("乐乐声场 · Lele Pulse"));
    setMinimumSize(1000, 640);
    resize(1380, 860);

    m_nam = new QNetworkAccessManager(this);
    m_library = new LocalLibraryManager(this);
    m_playlists = new PlaylistManager(this);
    m_library->load();
    m_playlists->load();

    m_controller = new PlaybackController(m_nam, m_library, m_playlists, this);
    m_covers = new CoverCache(m_nam, this);

    // 底层主布局：左侧导航 + 中央工作台
    auto *central = new Wallpaper(this);
    connect(m_controller, &PlaybackController::playbackStateChanged, central, &Wallpaper::setPlaying);
    connect(m_controller, &PlaybackController::currentCoverChanged, central,
            [central](const QImage &, const QColor &color) { central->setAccent(color); });
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_sidebar = new SidebarWidget(m_library, m_playlists, central);
    root->addWidget(m_sidebar);

    m_centerHost = new QWidget(central);
    auto *cl = new QVBoxLayout(m_centerHost);
    cl->setContentsMargins(0, 0, 0, 0);
    cl->setSpacing(0);

    m_topBar = new TopBarWidget(m_centerHost);
    cl->addWidget(m_topBar);
    connect(m_topBar, &TopBarWidget::appearanceRequested, central, &Wallpaper::configure);

    m_pages = new QStackedWidget(m_centerHost);
    m_libraryPage = new LibraryPage(m_library, m_playlists, m_controller, m_covers, m_pages);
    m_discoverPage = new DiscoverPage(m_controller, m_pages);
    m_playlistPage = new PlaylistPage(m_playlists, m_controller, m_covers, m_pages);
    m_pages->addWidget(m_libraryPage);
    m_pages->addWidget(m_discoverPage);
    m_pages->addWidget(m_playlistPage);
    cl->addWidget(m_pages, 1);
    root->addWidget(m_centerHost, 1);
    setCentralWidget(central);

    // 浮动层：右侧可滑动搜索抽屉（含双态滑块）
    m_drawer = new SearchSlideDrawer(m_library, m_playlists, m_controller, m_covers, central);
    m_drawer->setOpen(false, false);

    // 浮动层：沉浸式黑胶歌词与队列
    m_nowPlaying = new NowPlayingOverlay(m_controller, m_playlists, m_covers, central);
    m_nowPlaying->hide();

    // 浮动层：底部悬浮圆角播放控制栏（始终位于沉浸层与主工作台上方）
    m_dock = new PlayerDockWidget(m_controller, m_playlists, m_covers, central);

    cl->setContentsMargins(0, 0, 0, m_dock->height() + 24);

    // 顶层：由点到面圆形波纹主题切换遮罩层
    m_ripple = new RippleTransitionOverlay(this);

    // 轻提示
    m_toast = new QLabel(central);
    m_toast->setAlignment(Qt::AlignCenter);
    m_toast->hide();

    m_npAnim = new QVariantAnimation(this);
    m_npAnim->setDuration(360);
    m_npAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_npAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_npProgress = v.toReal();
        layoutFloatingLayers();
    });
    connect(m_npAnim, &QVariantAnimation::finished, this, [this]() {
        if (!m_npOpen) m_nowPlaying->hide();
    });

    // 信号连接
    connect(m_sidebar, &SidebarWidget::routeSelected, this, &MainWindow::navigateTo);
    connect(m_sidebar, &SidebarWidget::newPlaylistRequested, this, [this]() { openPlaylistDialog(); });
    connect(m_sidebar, &SidebarWidget::importFolderRequested, this, &MainWindow::importFolder);

    connect(m_topBar, &TopBarWidget::backRequested, this, [this]() {
        if (m_backHistory.isEmpty()) return;
        m_forwardHistory.append(m_currentRoute);
        showRoute(m_backHistory.takeLast());
    });
    connect(m_topBar, &TopBarWidget::forwardRequested, this, [this]() {
        if (m_forwardHistory.isEmpty()) return;
        m_backHistory.append(m_currentRoute);
        showRoute(m_forwardHistory.takeLast());
    });
    connect(m_topBar, &TopBarWidget::viewModeChanged, m_libraryPage, &LibraryPage::setGridMode);
    connect(m_topBar, &TopBarWidget::paletteSwitchRequested, this, [this](ClashPalette id, const QPoint &origin) {
        switchThemeWithRipple(false, id, origin);
    });
    connect(m_topBar, &TopBarWidget::darkToggleRequested, this, [this](const QPoint &origin) {
        switchThemeWithRipple(true, ThemeManager::instance().clashPalette(), origin);
    });
    connect(m_topBar, &TopBarWidget::drawerToggleRequested, m_drawer, &SearchSlideDrawer::toggleOpen);

    connect(m_drawer, &SearchSlideDrawer::openProgressChanged, this, [this](qreal) {
        m_topBar->setDrawerOpen(m_drawer->isOpen());
        layoutFloatingLayers();
    });
    connect(m_drawer, &SearchSlideDrawer::requestImportFolder, this, &MainWindow::importFolder);

    connect(m_libraryPage, &LibraryPage::importFolderRequested, this, &MainWindow::importFolder);
    connect(m_libraryPage, &LibraryPage::importFilesRequested, this, &MainWindow::importFiles);
    connect(m_discoverPage, &DiscoverPage::openSearchDrawerOnline, this, [this](const QString &kw, const QString &prov) {
        if (kw.isEmpty()) {
            m_drawer->setOpen(true, true);
            m_drawer->setModeOnline(true, true);
        } else {
            m_drawer->searchOnlineKeyword(kw, prov);
        }
    });

    connect(m_playlistPage, &PlaylistPage::editPlaylistRequested, this, &MainWindow::openPlaylistDialog);
    connect(m_playlistPage, &PlaylistPage::playlistDeleted, this, [this]() {
        m_backHistory.removeAll(m_currentRoute);
        m_forwardHistory.clear();
        if (!m_backHistory.isEmpty() && m_backHistory.last() == QLatin1String("library"))
            m_backHistory.removeLast();
        showRoute(QStringLiteral("library"));
    });

    connect(m_dock, &PlayerDockWidget::openNowPlayingRequested, this, [this]() {
        m_nowPlaying->setActiveTab(0);
        setNowPlayingOpen(!m_npOpen);
    });
    connect(m_dock, &PlayerDockWidget::openQueueRequested, this, [this]() {
        m_nowPlaying->setActiveTab(1);
        setNowPlayingOpen(true);
    });

    connect(m_nowPlaying, &NowPlayingOverlay::closeRequested, this, [this]() { setNowPlayingOpen(false); });
    connect(m_nowPlaying, &NowPlayingOverlay::paletteSwitchRequested, this, [this](ClashPalette id, const QPoint &origin) {
        switchThemeWithRipple(false, id, origin);
    });
    connect(m_nowPlaying, &NowPlayingOverlay::darkToggleRequested, this, [this](const QPoint &origin) {
        switchThemeWithRipple(true, ThemeManager::instance().clashPalette(), origin);
    });

    connect(m_controller, &PlaybackController::statusMessage, this, &MainWindow::showToast);
    setupShortcuts();
    applyThemeAll();
    navigateTo(QStringLiteral("library"));
    QTimer::singleShot(0, this, &MainWindow::layoutFloatingLayers);
}

void MainWindow::setupShortcuts()
{
    auto *scSpace = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(scSpace, &QShortcut::activated, this, [this]() {
        if (auto *dot = qobject_cast<PaletteDotButton *>(QApplication::focusWidget()))
            switchThemeWithRipple(false, dot->paletteId(), dot->mapToGlobal(dot->rect().center()));
        else
            m_controller->togglePlayPause();
    });

    auto *scK = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
    connect(scK, &QShortcut::activated, this, [this]() {
        if (!m_npOpen) m_drawer->setOpen(!m_drawer->isOpen(), false);
    });

    auto *scF = new QShortcut(QKeySequence(QStringLiteral("Ctrl+F")), this);
    connect(scF, &QShortcut::activated, this, [this]() {
        if (m_npOpen) return;
        m_drawer->setOpen(true, false);
        m_drawer->focusSearch();
    });
    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escape, &QShortcut::activated, this, [this]() {
        if (m_npOpen) setNowPlayingOpen(false);
        else if (m_drawer->isOpen()) m_drawer->setOpen(false, false);
    });

    auto *scLeft = new QShortcut(QKeySequence(Qt::Key_Left), this);
    connect(scLeft, &QShortcut::activated, m_controller, [this]() { m_controller->seekRelative(-5000); });
    auto *scRight = new QShortcut(QKeySequence(Qt::Key_Right), this);
    connect(scRight, &QShortcut::activated, m_controller, [this]() { m_controller->seekRelative(5000); });
    auto *scPrev = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Left")), this);
    connect(scPrev, &QShortcut::activated, m_controller, &PlaybackController::previous);
    auto *scNext = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Right")), this);
    connect(scNext, &QShortcut::activated, m_controller, &PlaybackController::next);
    connect(qApp, &QApplication::focusChanged, this, [=](QWidget *, QWidget *now) {
        const bool editing = qobject_cast<QLineEdit *>(now) || qobject_cast<QTextEdit *>(now);
        for (auto *key : {scSpace, scLeft, scRight, scPrev, scNext})
            key->setEnabled(!editing);
    });
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    m_sidebar->setCompact(width() < 1120);
    layoutFloatingLayers();
}

void MainWindow::layoutFloatingLayers()
{
    if (!centralWidget())
        return;
    const QSize sz = centralWidget()->size();
    const int visDrawer = m_drawer->visibleWidth();

    // 抽屉覆盖内容区，展开时保持歌曲列、顶栏和播放控件的位置。
    m_centerHost->setContentsMargins(0, 0, SearchSlideDrawer::kGripWidth, 0);
    const int top = m_topBar->height();
    m_drawer->setGeometry(sz.width() - visDrawer, top, SearchSlideDrawer::kTotalWidth,
                          sz.height() - top - m_dock->height() - 24);
    m_drawer->raise();

    // 沉浸式歌词浮层
    if (m_npProgress > 0.001) {
        const int yOffset = int((1.0 - m_npProgress) * sz.height());
        m_nowPlaying->setGeometry(0, yOffset, sz.width(), sz.height());
        m_nowPlaying->raise();
    }

    // 底部悬浮播放栏
    const int dockLeft = m_npProgress > 0.4 ? 28 : m_sidebar->width() + 20;
    const int dockRight = m_npProgress > 0.4 ? 28 : SearchSlideDrawer::kGripWidth + 20;
    const int dockW = qMax(480, qMin(1080, sz.width() - dockLeft - dockRight));
    const int dockX = dockLeft + (qMax(0, sz.width() - dockLeft - dockRight - dockW)) / 2;
    m_dock->setGeometry(dockX, sz.height() - m_dock->height() - 16, dockW, m_dock->height());
    m_dock->raise();

    if (m_toast->isVisible()) {
        m_toast->adjustSize();
        m_toast->move((sz.width() - m_toast->width()) / 2, 18);
        m_toast->raise();
    }
    if (m_ripple && m_ripple->isVisible()) {
        m_ripple->setGeometry(rect());
        m_ripple->raise();
    }
}

void MainWindow::navigateTo(const QString &route)
{
    if (route != m_currentRoute) {
        m_backHistory.append(m_currentRoute);
        m_forwardHistory.clear();
    }
    showRoute(route);
}

void MainWindow::showRoute(const QString &route)
{
    m_topBar->setHistoryEnabled(!m_backHistory.isEmpty(), !m_forwardHistory.isEmpty());
    if (m_drawer->isOpen()) m_drawer->setOpen(false, false);
    m_currentRoute = route;
    m_sidebar->setActiveRoute(route);
    if (m_npOpen)
        setNowPlayingOpen(false);

    if (route == QLatin1String("library")) {
        m_pages->setCurrentWidget(m_libraryPage);
        m_topBar->setShowViewToggle(true);
    } else if (route == QLatin1String("discover")) {
        m_pages->setCurrentWidget(m_discoverPage);
        m_topBar->setShowViewToggle(false);
    } else if (route.startsWith(QLatin1String("playlist:"))) {
        const QString pid = route.mid(9);
        m_playlistPage->setPlaylistId(pid);
        m_pages->setCurrentWidget(m_playlistPage);
        m_topBar->setShowViewToggle(false);
    }
}

void MainWindow::switchThemeWithRipple(bool toggleDark, ClashPalette targetPalette, const QPoint &globalOrigin)
{
    if (!toggleDark && ThemeManager::instance().clashPalette() == targetPalette)
        return;

    const QPoint originInWin = mapFromGlobal(globalOrigin);
    const QPixmap oldSnap = grab();
    m_ripple->prepareCover(this, originInWin, oldSnap);

    if (toggleDark)
        ThemeManager::instance().toggleDark();
    else
        ThemeManager::instance().setPalette(targetPalette);

    applyThemeAll();
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    m_ripple->beginReveal(520);
}

void MainWindow::applyThemeAll()
{
    qApp->setStyleSheet(ThemeManager::instance().buildStylesheet());
    static_cast<Wallpaper *>(centralWidget())->refresh();
    m_sidebar->applyTheme();
    m_topBar->applyTheme();
    m_drawer->applyTheme();
    m_dock->applyTheme();
    m_libraryPage->applyTheme();
    m_discoverPage->applyTheme();
    m_playlistPage->applyTheme();
    m_nowPlaying->applyTheme();

    const ThemeColors &c = ThemeManager::instance().palette();
    m_toast->setStyleSheet(
        QStringLiteral("background: %1; color: %2; border-radius: 16px; padding: 7px 18px; "
                       "font-size: 12px; font-weight: 700;")
            .arg(c.ink.name(), c.canvas.name()));
    update();
}

void MainWindow::setNowPlayingOpen(bool open, bool animated)
{
    m_npOpen = open;
    if (open) {
        m_nowPlaying->refreshState();
        m_nowPlaying->show();
    }
    m_npAnim->stop();
    if (animated) {
        m_npAnim->setStartValue(m_npProgress);
        m_npAnim->setEndValue(open ? 1.0 : 0.0);
        m_npAnim->start();
    } else {
        m_npProgress = open ? 1.0 : 0.0;
        if (!open) m_nowPlaying->hide();
        layoutFloatingLayers();
    }
}

void MainWindow::openPlaylistDialog(const QString &editingId)
{
    const Playlist *existing = editingId.isEmpty() ? nullptr : m_playlists->findPlaylist(editingId);
    QDialog dlg(this);
    dlg.setWindowTitle(existing ? QStringLiteral("编辑歌单") : QStringLiteral("新建撞色歌单"));
    dlg.setFixedWidth(380);

    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(22, 20, 22, 20);
    lay->setSpacing(12);

    auto *nameEdit = new QLineEdit(existing ? existing->name : QString(), &dlg);
    nameEdit->setPlaceholderText(QStringLiteral("歌单名称，例如：深夜城市漫游"));
    lay->addWidget(new QLabel(QStringLiteral("歌单名称"), &dlg));
    lay->addWidget(nameEdit);

    auto *descEdit = new QTextEdit(existing ? existing->description : QString(), &dlg);
    descEdit->setPlaceholderText(QStringLiteral("简短描述这个歌单的心情…"));
    descEdit->setFixedHeight(68);
    lay->addWidget(new QLabel(QStringLiteral("简介（可选）"), &dlg));
    lay->addWidget(descEdit);

    QString chosen = existing && !existing->accentColorHex.isEmpty()
                         ? existing->accentColorHex
                         : QStringLiteral("#0EA58A");
    auto *colorRow = new QHBoxLayout();
    const QStringList palette{QStringLiteral("#0EA58A"), QStringLiteral("#FF5A36"), QStringLiteral("#2552E8"),
                              QStringLiteral("#A8CE16"), QStringLiteral("#0284C7"), QStringLiteral("#F4C430")};
    QList<QPushButton *> colorBtns;
    auto syncColors = [&]() {
        for (QPushButton *b : colorBtns) {
            const QString hex = b->property("hex").toString();
            b->setStyleSheet(QStringLiteral("background: %1; border-radius: 10px; border: %2;")
                                 .arg(hex, hex == chosen ? QStringLiteral("2.5px solid #132A2E") : QStringLiteral("none")));
        }
    };
    for (const QString &hex : palette) {
        auto *b = new QPushButton(&dlg);
        b->setFixedSize(30, 30);
        b->setProperty("hex", hex);
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, &dlg, [&, hex]() { chosen = hex; syncColors(); });
        colorBtns.append(b);
        colorRow->addWidget(b);
    }
    colorRow->addStretch();
    syncColors();
    lay->addWidget(new QLabel(QStringLiteral("歌单标识色块"), &dlg));
    lay->addLayout(colorRow);

    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto *cancelBtn = new QPushButton(QStringLiteral("取消"), &dlg);
    cancelBtn->setObjectName(QStringLiteral("secondaryBtn"));
    auto *okBtn = new QPushButton(existing ? QStringLiteral("保存") : QStringLiteral("创建"), &dlg);
    okBtn->setObjectName(QStringLiteral("primaryBtn"));
    connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
    connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(okBtn);
    lay->addLayout(btnRow);

    if (dlg.exec() == QDialog::Accepted && !nameEdit->text().trimmed().isEmpty()) {
        if (existing) {
            m_playlists->updatePlaylist(existing->id, nameEdit->text().trimmed(), descEdit->toPlainText().trimmed(), chosen);
        } else {
            const QString newId = m_playlists->createPlaylist(nameEdit->text().trimmed(), descEdit->toPlainText().trimmed(), chosen);
            if (!newId.isEmpty()) navigateTo(QStringLiteral("playlist:") + newId);
        }
    }
}

void MainWindow::importFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择本地音乐文件夹"));
    if (dir.isEmpty()) return;
    const int added = m_library->addFolder(dir);
    showToast(QStringLiteral("已扫描文件夹，新增 %1 首本地曲目").arg(added));
}

void MainWindow::importFiles()
{
    QStringList patterns;
    for (const QString &ext : LocalMetadataReader::supportedAudioExtensions())
        patterns << QStringLiteral("*.") + ext;
    const QString filter = QStringLiteral("音频文件 (%1);;所有文件 (*.*)").arg(patterns.join(QLatin1Char(' ')));
    const QStringList files = QFileDialog::getOpenFileNames(this, QStringLiteral("选择音频文件"), QString(), filter);
    if (files.isEmpty()) return;
    const int added = m_library->addFiles(files);
    showToast(QStringLiteral("已导入 %1 首本地音频").arg(added));
}

void MainWindow::showToast(const QString &text)
{
    if (text.isEmpty()) return;
    m_toast->setText(text);
    m_toast->adjustSize();
    m_toast->move((centralWidget()->width() - m_toast->width()) / 2, 18);
    m_toast->show();
    m_toast->raise();
    QTimer::singleShot(2600, m_toast, [this, text]() {
        if (m_toast->text() == text) m_toast->hide();
    });
}

void MainWindow::runUiVerification(const QString &outDir)
{
    QDir().mkpath(outDir);
    m_playlists->setDemoMode(true);

    auto makeTrack = [](const QString &id, const QString &title, const QString &artist,
                        const QString &album, int ms, bool online, const QString &extOrProv) {
        Track t;
        t.id = id;
        t.sourceType = online ? Track::SourceType::Online : Track::SourceType::Local;
        t.title = title;
        t.artist = artist;
        t.album = album;
        t.durationMs = ms;
        if (online) t.providerKey = extOrProv;
        else t.filePath = QStringLiteral("D:/Music/%1.%2").arg(title, extOrProv);
        return t;
    };

    const QVector<Track> demoLocal{
        makeTrack("d1", QStringLiteral("晴天"), QStringLiteral("周杰伦"), QStringLiteral("叶惠美"), 269000, false, "flac"),
        makeTrack("d2", QStringLiteral("First Love"), QStringLiteral("宇多田ヒカル"), QStringLiteral("First Love"), 257000, false, "wav"),
        makeTrack("d3", QStringLiteral("披星戴月的想你"), QStringLiteral("告五人"), QStringLiteral("肯定句"), 356000, false, "flac"),
        makeTrack("d4", QStringLiteral("Lemon"), QStringLiteral("米津玄師"), QStringLiteral("STRAY SHEEP"), 255000, false, "aac"),
        makeTrack("d5", QStringLiteral("遇见"), QStringLiteral("孙燕姿"), QStringLiteral("The Moment"), 208000, false, "flac"),
        makeTrack("d6", QStringLiteral("Merry Christmas Mr. Lawrence"), QStringLiteral("坂本龍一"), QStringLiteral("1996"), 286000, false, "flac"),
    };
    const QVector<Track> demoOnline{
        makeTrack("o1", QStringLiteral("Plastic Love"), QStringLiteral("竹内まりや"), QStringLiteral("Variety"), 291000, true, "netease"),
        makeTrack("o2", QStringLiteral("RIDE ON TIME"), QStringLiteral("山下達郎"), QStringLiteral("RIDE ON TIME"), 265000, true, "netease"),
        makeTrack("o3", QStringLiteral("真夜中のドア / Stay With Me"), QStringLiteral("松原みき"), QStringLiteral("Pocket Park"), 312000, true, "netease"),
    };
    const QVector<LyricLine> demoLyrics{
        {20000, QStringLiteral("故事的小黄花 从出生那年就飘着")},
        {45000, QStringLiteral("童年的荡秋千 随记忆一直晃到现在")},
        {72000, QStringLiteral("Re So So Si Do Si La So La Si Si Si Si La Si La So")},
        {102000, QStringLiteral("吹着前奏望着天空 我想起花瓣试着掉落")},
        {128000, QStringLiteral("为你翘课的那一天 花落的那一天")},
        {152000, QStringLiteral("教室的那一间 我怎么看不见")},
        {178000, QStringLiteral("消失的下雨天 我好想再淋一遍")},
        {205000, QStringLiteral("没想到失去的勇气我还留着")},
    };

    m_library->setDemoTracks(demoLocal);
    for (int i : {0, 2})
        if (!m_playlists->isFavorite(demoLocal[i].id))
            m_playlists->toggleFavorite(demoLocal[i]);
    m_drawer->setDemoOnlineResults(demoOnline, QStringLiteral("City Pop"));
    m_controller->setDemoState(demoLocal[0], QImage(), ThemeManager::instance().palette().primary, demoLyrics, 108000, 269000);

    resize(1360, 860);
    show();

    auto settle = [this]() {
        layoutFloatingLayers();
        QApplication::processEvents();
        QApplication::processEvents();
    };

    ThemeManager::instance().setPalette(ClashPalette::MintPersimmon, false);
    ThemeManager::instance().setDark(false, false);
    applyThemeAll();
    settle();
    grab().save(outDir + QStringLiteral("/00_studio.png"));
    navigateTo(QStringLiteral("discover"));
    m_topBar->backRequested();
    m_topBar->forwardRequested();
    m_topBar->backRequested();
    // Exercise the actual appearance controls without saving demo preferences.
    auto *wallpaper = static_cast<Wallpaper *>(centralWidget());
    QTimer::singleShot(240, this, [this, outDir]() {
        auto *dialog = findChild<QDialog *>("appearanceDialog");
        if (!dialog) return;
        dialog->grab().save(outDir + QStringLiteral("/06_settings.png"));
        dialog->findChild<QComboBox *>()->setCurrentIndex(1);
        dialog->findChild<QCheckBox *>("economy")->setChecked(true);
        grab().save(outDir + QStringLiteral("/07_meadow.png"));
        QTimer::singleShot(450, dialog, [this, dialog, outDir]() {
            grab().save(outDir + QStringLiteral("/08_meadow_moving.png"));
            dialog->findChild<QSlider *>("motionSpeed")->setValue(0);
            grab().save(outDir + QStringLiteral("/09_frozen.png"));
            QTimer::singleShot(200, dialog, [this, dialog, outDir]() {
                grab().save(outDir + QStringLiteral("/10_still.png"));
                dialog->reject();
            });
        });
    });
    wallpaper->configure();
    grab().save(outDir + QStringLiteral("/11_restored.png"));
    resize(1000, 640);
    settle();
    grab().save(outDir + QStringLiteral("/00_compact.png"));
    m_drawer->setOpen(true, false);
    settle();
    grab().save(outDir + QStringLiteral("/00_compact_search.png"));
    resize(1360, 860);

    // 1. 薄荷柿红浅色 + 右侧抽屉展开（在线模式）
    ThemeManager::instance().setPalette(ClashPalette::MintPersimmon, false);
    ThemeManager::instance().setDark(false, false);
    m_drawer->setOpen(true, false);
    m_drawer->setModeOnline(true, false);
    applyThemeAll();
    settle();
    const QPixmap snapLight = grab();
    snapLight.save(outDir + QStringLiteral("/01_mint_light_drawer_open.png"));

    // 2. 群青青柠深色 + 右侧抽屉展开（本地模式）
    ThemeManager::instance().setPalette(ClashPalette::UltramarineLime, false);
    ThemeManager::instance().setDark(true, false);
    m_drawer->setModeOnline(false, false);
    applyThemeAll();
    settle();
    grab().save(outDir + QStringLiteral("/02_ultramarine_dark_local.png"));

    // 3. 海盐蜜桃浅色 + 抽屉收起（仅露竖向撞色拉手）
    ThemeManager::instance().setPalette(ClashPalette::SeaSaltApricot, false);
    ThemeManager::instance().setDark(false, false);
    m_drawer->setOpen(false, false);
    applyThemeAll();
    settle();
    grab().save(outDir + QStringLiteral("/03_seasalt_light_collapsed.png"));

    // 4. 由点到面圆形波纹切换中间帧（薄荷浅色 -> 薄荷深色）
    ThemeManager::instance().setPalette(ClashPalette::MintPersimmon, false);
    ThemeManager::instance().setDark(true, false);
    m_drawer->setOpen(true, false);
    m_drawer->setModeOnline(true, false);
    applyThemeAll();
    settle();
    m_ripple->setProgressForVerify(this, snapLight, QPoint(835, 34), 0.48);
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/04_theme_ripple_mid.png"));
    m_ripple->clearOverlay();

    // 5. 沉浸式黑胶封面与同步歌词页
    ThemeManager::instance().setPalette(ClashPalette::MintPersimmon, false);
    ThemeManager::instance().setDark(false, false);
    applyThemeAll();
    setNowPlayingOpen(true, false);
    settle();
    grab().save(outDir + QStringLiteral("/05_now_playing_lyrics.png"));
}
