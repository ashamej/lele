#include "ui/theme/wallpaper.h"
#include "searchdrawer.h"

#include <QEasingCurve>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include "core/playback/playbackcontroller.h"
#include "core/playlist/playlistmanager.h"
#include "data/metadata/locallibrarymanager.h"
#include "services/online/onlineprovider.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/covercache.h"
#include "ui/widgets/icons.h"
#include "utils/formatutils.h"

namespace {
QColor lerpColor(const QColor &a, const QColor &b, qreal t)
{
    return QColor(int(a.red() + (b.red() - a.red()) * t),
                  int(a.green() + (b.green() - a.green()) * t),
                  int(a.blue() + (b.blue() - a.blue()) * t),
                  int(a.alpha() + (b.alpha() - a.alpha()) * t));
}
} // namespace

// ======================== DualModeSwitch ========================

DualModeSwitch::DualModeSwitch(QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(42);
    setCursor(Qt::PointingHandCursor);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(280);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_pos = v.toReal();
        update();
    });
}

void DualModeSwitch::setLabels(const QString &left, const QString &right)
{
    m_leftLabel = left;
    m_rightLabel = right;
    update();
}

void DualModeSwitch::setAccentColors(const QColor &leftColor, const QColor &leftText,
                                     const QColor &rightColor, const QColor &rightText)
{
    m_leftColor = leftColor;
    m_leftText = leftText;
    m_rightColor = rightColor;
    m_rightText = rightText;
    m_useCustomColors = true;
    update();
}

void DualModeSwitch::setCurrentIndex(int index, bool animated)
{
    const int clamped = qBound(0, index, 1);
    if (m_index == clamped && m_anim->state() != QAbstractAnimation::Running)
        return;
    m_index = clamped;
    m_anim->stop();
    if (animated) {
        m_anim->setStartValue(m_pos);
        m_anim->setEndValue(qreal(m_index));
        m_anim->start();
    } else {
        m_pos = qreal(m_index);
        update();
    }
    emit indexChanged(m_index);
}

void DualModeSwitch::mousePressEvent(QMouseEvent *event)
{
    const int target = event->position().x() < width() / 2.0 ? 0 : 1;
    setCurrentIndex(target, true);
}

void DualModeSwitch::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(QPen(c.border, 1.0));
    p.setBrush(c.surfaceAlt);
    p.drawRoundedRect(track, track.height() / 2.0, track.height() / 2.0);

    const qreal pad = 4.0;
    const qreal pillW = (width() - pad * 2.0) / 2.0;
    const qreal pillX = pad + m_pos * pillW;
    const QRectF pill(pillX, pad, pillW, height() - pad * 2.0);

    const QColor cLeft = m_useCustomColors ? m_leftColor : c.primary;
    const QColor cRight = m_useCustomColors ? m_rightColor : c.clash;
    const QColor tLeft = m_useCustomColors ? m_leftText : c.onPrimary;
    const QColor tRight = m_useCustomColors ? m_rightText : c.onClash;

    p.setPen(Qt::NoPen);
    p.setBrush(lerpColor(cLeft, cRight, m_pos));
    p.drawRoundedRect(pill, pill.height() / 2.0, pill.height() / 2.0);

    QFont f = font();
    f.setPixelSize(13);
    f.setBold(true);
    p.setFont(f);

    const QRectF leftRect(pad, 0, pillW, height());
    const QRectF rightRect(pad + pillW, 0, pillW, height());
    p.setPen(lerpColor(tLeft, c.muted, m_pos));
    p.drawText(leftRect, Qt::AlignCenter, m_leftLabel);
    p.setPen(lerpColor(c.muted, tRight, m_pos));
    p.drawText(rightRect, Qt::AlignCenter, m_rightLabel);
}

// ======================== SlidingPanelStack ========================

SlidingPanelStack::SlidingPanelStack(QWidget *parent)
    : QWidget(parent)
{
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(300);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_progress = v.toReal();
        update();
    });
    connect(m_anim, &QVariantAnimation::finished, this, [this]() {
        m_animating = false;
        m_fromSnap = QPixmap();
        m_toSnap = QPixmap();
        for (int i = 0; i < m_panels.size(); ++i)
            m_panels[i]->setVisible(i == m_index);
        update();
    });
}

void SlidingPanelStack::addPanel(QWidget *panel)
{
    panel->setParent(this);
    panel->setGeometry(rect());
    panel->setVisible(m_panels.isEmpty());
    m_panels.append(panel);
}

void SlidingPanelStack::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    for (QWidget *w : m_panels)
        w->setGeometry(rect());
}

void SlidingPanelStack::setCurrentIndex(int index, bool animated)
{
    if (index < 0 || index >= m_panels.size())
        return;

    if (!animated || index == m_index || !isVisible() || width() <= 0) {
        m_anim->stop();
        m_animating = false;
        m_index = index;
        m_fromSnap = QPixmap();
        m_toSnap = QPixmap();
        for (int i = 0; i < m_panels.size(); ++i) {
            m_panels[i]->setGeometry(rect());
            m_panels[i]->setVisible(i == m_index);
        }
        update();
        return;
    }

    m_fromIndex = m_index;
    m_toIndex = index;
    m_index = index;

    m_panels[m_fromIndex]->setGeometry(rect());
    m_panels[m_toIndex]->setGeometry(rect());
    m_panels[m_fromIndex]->show();
    m_fromSnap = m_panels[m_fromIndex]->grab();
    m_panels[m_toIndex]->show();
    m_toSnap = m_panels[m_toIndex]->grab();
    m_panels[m_fromIndex]->hide();
    m_panels[m_toIndex]->hide();

    m_animating = true;
    m_progress = 0.0;
    m_anim->stop();
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->start();
}

void SlidingPanelStack::paintEvent(QPaintEvent *)
{
    if (!m_animating || m_fromSnap.isNull() || m_toSnap.isNull())
        return;
    QPainter p(this);
    const qreal dir = (m_toIndex > m_fromIndex) ? 1.0 : -1.0;
    const qreal w = width();
    p.drawPixmap(QPointF(-dir * m_progress * w, 0), m_fromSnap);
    p.drawPixmap(QPointF(dir * (1.0 - m_progress) * w, 0), m_toSnap);
}

// ======================== DrawerGripButton ========================

DrawerGripButton::DrawerGripButton(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(SearchSlideDrawer::kGripWidth, 126);
    setCursor(Qt::PointingHandCursor);
}

void DrawerGripButton::setState(bool open, bool onlineMode)
{
    m_open = open;
    m_onlineMode = onlineMode;
    update();
}

void DrawerGripButton::mousePressEvent(QMouseEvent *)
{
    emit clicked();
}

void DrawerGripButton::enterEvent(QEnterEvent *)
{
    m_hovered = true;
    update();
}

void DrawerGripButton::leaveEvent(QEvent *)
{
    m_hovered = false;
    update();
}

void DrawerGripButton::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor bg = m_onlineMode ? c.clash : c.primary;
    if (m_hovered)
        bg = bg.lighter(108);
    const QColor fg = m_onlineMode ? c.onClash : c.onPrimary;

    QPainterPath shape;
    const qreal r = 15.0;
    shape.moveTo(width(), 0);
    shape.lineTo(r, 0);
    shape.quadTo(0, 0, 0, r);
    shape.lineTo(0, height() - r);
    shape.quadTo(0, height(), r, height());
    shape.lineTo(width(), height());
    shape.closeSubpath();

    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawPath(shape);

    // 顶部方向箭头
    const QPixmap arrow = Icons::pixmap(m_open ? AppIcon::ChevronRight : AppIcon::ChevronLeft, fg, 16);
    p.drawPixmap(QRect((width() - 16) / 2, 12, 16, 16), arrow);

    // 竖排文字
    QFont f = font();
    f.setPixelSize(12);
    f.setBold(true);
    p.setFont(f);
    p.setPen(fg);
    const QString text = m_onlineMode ? QStringLiteral("在线搜索") : QStringLiteral("本地检索");
    int y = 34;
    for (const QChar &ch : text) {
        p.drawText(QRect(0, y, width(), 18), Qt::AlignCenter, QString(ch));
        y += 17;
    }

    // 底部亮色圆点装饰
    p.setBrush(c.highlight);
    p.drawEllipse(QPointF(width() / 2.0, height() - 14.0), 3.6, 3.6);
}

// ======================== SearchSlideDrawer ========================

SearchSlideDrawer::SearchSlideDrawer(LocalLibraryManager *library,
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
    setFixedWidth(kTotalWidth);

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 左侧撞色拉手
    auto *gripCol = new QVBoxLayout();
    gripCol->setContentsMargins(0, 0, 0, 0);
    gripCol->addStretch();
    m_grip = new DrawerGripButton(this);
    gripCol->addWidget(m_grip);
    gripCol->addStretch();
    root->addLayout(gripCol);

    // 右侧抽屉卡片主体
    m_card = new QWidget(this);
    m_card->setFixedWidth(kPanelWidth);
    auto *cardLayout = new QVBoxLayout(m_card);
    cardLayout->setContentsMargins(18, 20, 18, 12);
    cardLayout->setSpacing(14);

    // 顶行：标题 + 关闭按钮
    auto *hdr = new QHBoxLayout();
    m_titleLabel = new QLabel(QStringLiteral("快捷检索抽屉"), m_card);
    QFont tf = m_titleLabel->font();
    tf.setPixelSize(15);
    tf.setBold(true);
    m_titleLabel->setFont(tf);
    hdr->addWidget(m_titleLabel);
    hdr->addStretch();

    m_closeBtn = new QPushButton(m_card);
    m_closeBtn->setObjectName(QStringLiteral("ghostBtn"));
    m_closeBtn->setFixedSize(30, 30);
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    hdr->addWidget(m_closeBtn);
    cardLayout->addLayout(hdr);

    // 双态滑块开关：本地曲库 <-> 在线搜索
    m_modeSwitch = new DualModeSwitch(m_card);
    m_modeSwitch->setLabels(QStringLiteral("本地曲库"), QStringLiteral("在线搜索"));
    m_modeSwitch->setCurrentIndex(1, false);
    cardLayout->addWidget(m_modeSwitch);

    // 横向滑动面板容器
    m_stack = new SlidingPanelStack(m_card);
    auto *localPanel = new QWidget();
    auto *onlinePanel = new QWidget();
    buildLocalPanel(localPanel);
    buildOnlinePanel(onlinePanel);
    m_stack->addPanel(localPanel);
    m_stack->addPanel(onlinePanel);
    m_stack->setCurrentIndex(1, false);
    cardLayout->addWidget(m_stack, 1);

    root->addWidget(m_card, 1);

    // 滑出/收起动画
    m_slideAnim = new QVariantAnimation(this);
    m_slideAnim->setDuration(360);
    m_slideAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_slideAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_openProgress = v.toReal();
        emit openProgressChanged(m_openProgress);
    });

    connect(m_grip, &DrawerGripButton::clicked, this, &SearchSlideDrawer::toggleOpen);
    connect(m_closeBtn, &QPushButton::clicked, this, [this]() { setOpen(false); });
    connect(m_modeSwitch, &DualModeSwitch::indexChanged, this, [this](int idx) {
        if (m_stack->currentIndex() != idx)
            m_stack->setCurrentIndex(idx, true);
        m_grip->setState(m_open, idx == 1);
        if (idx == 0)
            refreshLocalResults();
    });

    // 绑定所有在线 provider 信号
    for (const QString &key : m_controller->providerKeys()) {
        if (OnlineProvider *p = m_controller->provider(key)) {
            connect(p, &OnlineProvider::searchFinished, this, [this, key](const QList<OnlineSong> &songs) {
                if (key != m_activeProvider)
                    return;
                m_onlineBusy = false;
                m_onlineError.clear();
                m_onlineResults.clear();
                for (const OnlineSong &s : songs)
                    m_onlineResults.append(Track::fromOnlineSong(key, s));
                rebuildOnlineResults();
            });
            connect(p, &OnlineProvider::searchFailed, this, [this, key](const QString &msg) {
                if (key != m_activeProvider)
                    return;
                m_onlineBusy = false;
                m_onlineError = msg;
                rebuildOnlineResults();
            });
        }
    }

    connect(m_library, &LocalLibraryManager::libraryChanged, this, &SearchSlideDrawer::refreshLocalResults);
    connect(m_controller, &PlaybackController::loginStateChanged, this, &SearchSlideDrawer::refreshLoginState);
    connect(m_controller, &PlaybackController::currentTrackChanged, this, [this](const Track &) {
        refreshLocalResults();
        rebuildOnlineResults();
    });
    connect(m_playlists, &PlaylistManager::favoritesChanged, this, [this](const QString &, bool) {
        refreshLocalResults();
        rebuildOnlineResults();
    });
    connect(m_covers, &CoverCache::coverLoaded, this, [this](const QString &) {
        rebuildOnlineResults();
    });

    applyTheme();
    refreshLocalResults();
    refreshLoginState();
}

void SearchSlideDrawer::buildLocalPanel(QWidget *panel)
{
    auto *lay = new QVBoxLayout(panel);
    lay->setContentsMargins(0, 2, 0, 0);
    lay->setSpacing(10);

    m_localInput = new QLineEdit(panel);
    m_localInput->setPlaceholderText(QStringLiteral("筛选本地歌名、歌手或专辑…"));
    m_localInput->setClearButtonEnabled(true);
    connect(m_localInput, &QLineEdit::textChanged, this, &SearchSlideDrawer::refreshLocalResults);
    lay->addWidget(m_localInput);

    auto *statRow = new QHBoxLayout();
    m_localStatLabel = new QLabel(panel);
    statRow->addWidget(m_localStatLabel);
    statRow->addStretch();
    m_localImportBtn = new QPushButton(QStringLiteral("+ 导入目录"), panel);
    m_localImportBtn->setObjectName(QStringLiteral("softPrimaryBtn"));
    m_localImportBtn->setCursor(Qt::PointingHandCursor);
    m_localImportBtn->setFixedHeight(28);
    connect(m_localImportBtn, &QPushButton::clicked, this, &SearchSlideDrawer::requestImportFolder);
    statRow->addWidget(m_localImportBtn);
    lay->addLayout(statRow);

    auto *scroll = new QScrollArea(panel);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *container = new QWidget();
    container->setStyleSheet(QStringLiteral("background: transparent;"));
    m_localListLayout = new QVBoxLayout(container);
    m_localListLayout->setContentsMargins(0, 2, 6, 88);
    m_localListLayout->setSpacing(8);
    m_localListLayout->addStretch();
    scroll->setWidget(container);
    lay->addWidget(scroll, 1);
}

void SearchSlideDrawer::buildOnlinePanel(QWidget *panel)
{
    auto *lay = new QVBoxLayout(panel);
    lay->setContentsMargins(0, 2, 0, 0);
    lay->setSpacing(10);

    // 平台切换胶囊 + 登录状态按钮
    auto *provRow = new QHBoxLayout();
    provRow->setSpacing(6);
    const QList<QPair<QString, QString>> defs{
        {QStringLiteral("netease"), QStringLiteral("网易云")},
        {QStringLiteral("kuwo"), QStringLiteral("酷我")},
        {QStringLiteral("qq"), QStringLiteral("QQ 音乐")},
    };
    for (const auto &d : defs) {
        auto *btn = new QPushButton(d.second, panel);
        btn->setProperty("providerKey", d.first);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(28);
        connect(btn, &QPushButton::clicked, this, [this, key = d.first]() {
            m_activeProvider = key;
            updateProviderButtons();
            refreshLoginState();
            if (!m_onlineInput->text().trimmed().isEmpty())
                triggerOnlineSearch();
        });
        m_providerBtns.append(btn);
        provRow->addWidget(btn);
    }
    provRow->addStretch();

    m_loginBtn = new QPushButton(QStringLiteral("登录"), panel);
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    m_loginBtn->setFixedHeight(28);
    connect(m_loginBtn, &QPushButton::clicked, this, [this]() {
        m_controller->loginOrManagePlatform(m_activeProvider, window());
    });
    provRow->addWidget(m_loginBtn);
    lay->addLayout(provRow);

    // 搜索栏 + 撞色搜索按钮
    auto *searchRow = new QHBoxLayout();
    searchRow->setSpacing(8);
    m_onlineInput = new QLineEdit(panel);
    m_onlineInput->setPlaceholderText(QStringLiteral("搜歌名、歌手，回车检索…"));
    m_onlineInput->setClearButtonEnabled(true);
    connect(m_onlineInput, &QLineEdit::returnPressed, this, &SearchSlideDrawer::triggerOnlineSearch);
    searchRow->addWidget(m_onlineInput, 1);

    m_onlineSearchBtn = new QPushButton(QStringLiteral("搜索"), panel);
    m_onlineSearchBtn->setObjectName(QStringLiteral("clashBtn"));
    m_onlineSearchBtn->setCursor(Qt::PointingHandCursor);
    m_onlineSearchBtn->setFixedHeight(36);
    connect(m_onlineSearchBtn, &QPushButton::clicked, this, &SearchSlideDrawer::triggerOnlineSearch);
    searchRow->addWidget(m_onlineSearchBtn);
    lay->addLayout(searchRow);

    // 快捷关键词胶囊（紧凑 2x2，避免撑宽抽屉）
    m_quickChipsBox = new QWidget(panel);
    auto *chipLay = new QHBoxLayout(m_quickChipsBox);
    chipLay->setContentsMargins(0, 0, 0, 0);
    chipLay->setSpacing(6);
    const QStringList hotKeywords{QStringLiteral("City Pop"), QStringLiteral("晴天"), QStringLiteral("YOASOBI")};
    for (const QString &kw : hotKeywords) {
        auto *chip = new QPushButton(kw, m_quickChipsBox);
        chip->setObjectName(QStringLiteral("secondaryBtn"));
        chip->setStyleSheet(QStringLiteral("padding: 4px 10px; font-size: 11px; border-radius: 11px;"));
        chip->setCursor(Qt::PointingHandCursor);
        connect(chip, &QPushButton::clicked, this, [this, kw]() {
            searchOnlineKeyword(kw);
        });
        chipLay->addWidget(chip);
    }
    chipLay->addStretch();
    lay->addWidget(m_quickChipsBox);

    auto *statRow = new QHBoxLayout();
    auto *lbl = new QLabel(QStringLiteral("搜索结果"), panel);
    statRow->addWidget(lbl);
    statRow->addStretch();
    m_onlineStatLabel = new QLabel(QStringLiteral("0"), panel);
    statRow->addWidget(m_onlineStatLabel);
    lay->addLayout(statRow);

    auto *scroll = new QScrollArea(panel);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("QScrollArea { border: none; background: transparent; }"));
    auto *container = new QWidget();
    container->setStyleSheet(QStringLiteral("background: transparent;"));
    m_onlineListLayout = new QVBoxLayout(container);
    m_onlineListLayout->setContentsMargins(0, 2, 6, 88);
    m_onlineListLayout->setSpacing(8);
    m_onlineListLayout->addStretch();
    scroll->setWidget(container);
    lay->addWidget(scroll, 1);

    updateProviderButtons();
    rebuildOnlineResults();
}

int SearchSlideDrawer::visibleWidth() const
{
    return kGripWidth + int(kPanelWidth * m_openProgress);
}

void SearchSlideDrawer::setOpen(bool open, bool animated)
{
    if (m_open == open && m_slideAnim->state() != QAbstractAnimation::Running)
        return;
    m_open = open;
    m_grip->setState(m_open, isOnlineMode());
    m_card->setEnabled(open);
    if (open) focusSearch();
    m_slideAnim->stop();
    if (animated) {
        m_slideAnim->setStartValue(m_openProgress);
        m_slideAnim->setEndValue(m_open ? 1.0 : 0.0);
        m_slideAnim->start();
    } else {
        m_openProgress = m_open ? 1.0 : 0.0;
        emit openProgressChanged(m_openProgress);
    }
}

void SearchSlideDrawer::focusSearch()
{
    auto *input = isOnlineMode() ? m_onlineInput : m_localInput;
    input->setFocus(Qt::ShortcutFocusReason);
    input->selectAll();
}

void SearchSlideDrawer::toggleOpen()
{
    setOpen(!m_open, true);
}

void SearchSlideDrawer::setModeOnline(bool online, bool animated)
{
    const int target = online ? 1 : 0;
    m_stack->setCurrentIndex(target, animated);
    m_modeSwitch->setCurrentIndex(target, animated);
    m_grip->setState(m_open, online);
    if (!online)
        refreshLocalResults();
}

void SearchSlideDrawer::searchOnlineKeyword(const QString &keyword, const QString &providerKey)
{
    if (!providerKey.isEmpty()) {
        m_activeProvider = providerKey;
        updateProviderButtons();
        refreshLoginState();
    }
    setOpen(true, true);
    setModeOnline(true, true);
    m_onlineInput->setText(keyword);
    triggerOnlineSearch();
}

void SearchSlideDrawer::setDemoOnlineResults(const QVector<Track> &tracks, const QString &keyword)
{
    m_onlineInput->setText(keyword);
    m_onlineResults = tracks;
    m_onlineSearched = true;
    m_onlineBusy = false;
    m_onlineError.clear();
    rebuildOnlineResults();
}

void SearchSlideDrawer::triggerOnlineSearch()
{
    const QString kw = m_onlineInput->text().trimmed();
    if (kw.isEmpty())
        return;
    OnlineProvider *p = m_controller->provider(m_activeProvider);
    if (!p)
        return;
    m_onlineBusy = true;
    m_onlineSearched = true;
    m_onlineError.clear();
    m_onlineStatLabel->setText(QStringLiteral("检索中…"));
    rebuildOnlineResults();
    p->search(kw, 25);
}

void SearchSlideDrawer::refreshLoginState()
{
    const bool ready = m_controller->isPlatformLoggedIn(m_activeProvider);
    const ThemeColors &c = ThemeManager::instance().palette();
    m_loginBtn->setText(ready ? QStringLiteral("已就绪") : QStringLiteral("登录"));
    m_loginBtn->setIcon(Icons::icon(AppIcon::Key, ready ? c.primary : c.clash, 13));
    m_loginBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; border: 1px solid %2; border-radius: 14px; "
                       "padding: 0 10px; font-size: 11px; font-weight: 700; color: %3; }")
            .arg(c.surface.name(),
                 ready ? c.primary.name() : c.border.name(),
                 ready ? c.primary.name() : c.ink.name()));
}

void SearchSlideDrawer::updateProviderButtons()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    for (QPushButton *btn : m_providerBtns) {
        const bool active = btn->property("providerKey").toString() == m_activeProvider;
        if (active) {
            btn->setStyleSheet(
                QStringLiteral("QPushButton { background: %1; color: %2; border: none; border-radius: 14px; "
                               "padding: 0 12px; font-size: 12px; font-weight: 700; }")
                    .arg(c.primary.name(), c.onPrimary.name()));
        } else {
            btn->setStyleSheet(
                QStringLiteral("QPushButton { background: %1; color: %2; border: none; border-radius: 14px; "
                               "padding: 0 12px; font-size: 12px; font-weight: 600; } "
                               "QPushButton:hover { color: %3; }")
                    .arg(c.surfaceAlt.name(), c.muted.name(), c.ink.name()));
        }
    }
}

void SearchSlideDrawer::refreshLocalResults()
{
    const QString q = m_localInput ? m_localInput->text().trimmed() : QString();
    m_localResults = q.isEmpty() ? m_library->tracks() : m_library->search(q);
    if (m_localStatLabel) {
        const ThemeColors &c = ThemeManager::instance().palette();
        m_localStatLabel->setText(q.isEmpty()
                                      ? QStringLiteral("本地共 %1 首").arg(m_library->tracks().size())
                                      : QStringLiteral("匹配 %1 首本地曲目").arg(m_localResults.size()));
        m_localStatLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(c.muted.name()));
    }
    updateTrackList(m_localListLayout, m_localResults, false,
                    m_library->tracks().isEmpty()
                        ? QStringLiteral("本地曲库暂无曲目，点击「+ 导入目录」添加音乐")
                        : QStringLiteral("没有找到匹配的本地歌曲"));
}

void SearchSlideDrawer::rebuildOnlineResults()
{
    if (m_onlineBusy) {
        m_onlineStatLabel->setText(QStringLiteral("检索中…"));
        updateTrackList(m_onlineListLayout, {}, true, QStringLiteral("正在检索在线曲库…"));
        return;
    }
    if (!m_onlineError.isEmpty()) {
        m_onlineStatLabel->setText(QStringLiteral("失败"));
        updateTrackList(m_onlineListLayout, {}, true, m_onlineError);
        return;
    }
    m_onlineStatLabel->setText(QString::number(m_onlineResults.size()));
    m_quickChipsBox->setVisible(!m_onlineSearched || m_onlineResults.isEmpty());
    updateTrackList(m_onlineListLayout, m_onlineResults, true,
                    m_onlineSearched
                        ? QStringLiteral("未找到相关歌曲，换个关键词或切换平台试试")
                        : QStringLiteral("输入歌名或点击上方热词，立即检索三平台音源"));
}

void SearchSlideDrawer::updateTrackList(QVBoxLayout *layout,
                                        const QVector<Track> &tracks,
                                        bool isOnlineList,
                                        const QString &emptyHint)
{
    if (!layout)
        return;
    while (layout->count() > 0) {
        QLayoutItem *item = layout->takeAt(0);
        if (QWidget *w = item->widget()) {
            w->hide();
            w->setParent(nullptr);
            delete w;
        }
        delete item;
    }

    const ThemeColors &c = ThemeManager::instance().palette();
    if (tracks.isEmpty()) {
        auto *empty = new QLabel(emptyHint);
        empty->setWordWrap(true);
        empty->setAlignment(Qt::AlignCenter);
        empty->setStyleSheet(
            QStringLiteral("background: %1; border: 1px dashed rgba(%2,%3,%4,%5); border-radius: 16px; "
                           "padding: 28px 16px; color: %6; font-size: 12px;")
                .arg(c.surfaceAlt.name())
                .arg(c.border.red()).arg(c.border.green()).arg(c.border.blue()).arg(c.border.alpha())
                .arg(c.muted.name()));
        layout->addWidget(empty);
        layout->addStretch();
        return;
    }

    for (int i = 0; i < tracks.size(); ++i)
        layout->addWidget(createResultRow(tracks.at(i), tracks, i, isOnlineList));
    layout->addStretch();
}

QWidget *SearchSlideDrawer::createResultRow(const Track &track,
                                            const QVector<Track> &context,
                                            int idx,
                                            bool isOnline)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const bool active = m_controller->currentTrack().id == track.id && !track.id.isEmpty();
    const bool fav = m_playlists->isFavorite(track.id);

    auto *row = new QWidget();
    row->setFixedHeight(64);
    row->setObjectName(QStringLiteral("drawerRow"));
    const QColor bg = active ? (isOnline ? c.clashSoft : c.primarySoft) : c.canvas;
    const QColor bd = active ? (isOnline ? c.clash : c.primary) : c.border;
    row->setStyleSheet(
        QStringLiteral("QWidget#drawerRow { background: rgba(%1,%2,%3,%4); "
                       "border: 1px solid rgba(%5,%6,%7,%8); border-radius: 14px; }")
            .arg(bg.red()).arg(bg.green()).arg(bg.blue()).arg(bg.alpha())
            .arg(bd.red()).arg(bd.green()).arg(bd.blue()).arg(active ? 110 : bd.alpha()));

    auto *h = new QHBoxLayout(row);
    h->setContentsMargins(8, 8, 6, 8);
    h->setSpacing(8);

    auto *coverLbl = new QLabel(row);
    coverLbl->setFixedSize(42, 42);
    coverLbl->setPixmap(m_covers->coverFor(track, 42, 10));
    coverLbl->setStyleSheet(QStringLiteral("border: none; background: transparent;"));
    h->addWidget(coverLbl);

    auto *info = new QVBoxLayout();
    info->setSpacing(2);
    auto *title = new QLabel(track.title, row);
    title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    title->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 700; color: %1; background: transparent; border: none;")
                             .arg(active ? (isOnline ? c.clash.name() : c.primary.name()) : c.ink.name()));
    auto *sub = new QLabel(
        QStringLiteral("%1 · %2").arg(track.displayArtist(), FormatUtils::formatDurationMs(track.durationMs)), row);
    sub->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    sub->setStyleSheet(QStringLiteral("font-size: 11px; color: %1; background: transparent; border: none;").arg(c.muted.name()));
    info->addWidget(title);
    info->addWidget(sub);
    h->addLayout(info, 1);

    auto *playBtn = new QPushButton(row);
    playBtn->setObjectName(QStringLiteral("ghostBtn"));
    playBtn->setFixedSize(26, 26);
    playBtn->setCursor(Qt::PointingHandCursor);
    playBtn->setToolTip(QStringLiteral("立即播放"));
    playBtn->setIcon(Icons::icon(AppIcon::Play, c.primary, 14));
    connect(playBtn, &QPushButton::clicked, this, [this, context, idx]() {
        m_controller->playTrackList(context, idx);
    });
    h->addWidget(playBtn);

    auto *queueBtn = new QPushButton(row);
    queueBtn->setObjectName(QStringLiteral("ghostBtn"));
    queueBtn->setFixedSize(26, 26);
    queueBtn->setCursor(Qt::PointingHandCursor);
    queueBtn->setToolTip(QStringLiteral("下一首播放"));
    queueBtn->setIcon(Icons::icon(AppIcon::Queue, c.muted, 14));
    connect(queueBtn, &QPushButton::clicked, this, [this, track]() {
        m_controller->enqueueNext(track);
    });
    h->addWidget(queueBtn);

    auto *favBtn = new QPushButton(row);
    favBtn->setObjectName(QStringLiteral("ghostBtn"));
    favBtn->setFixedSize(26, 26);
    favBtn->setCursor(Qt::PointingHandCursor);
    favBtn->setToolTip(fav ? QStringLiteral("取消收藏") : QStringLiteral("收藏到我喜欢"));
    favBtn->setIcon(Icons::icon(fav ? AppIcon::HeartFilled : AppIcon::Heart,
                                fav ? c.clash : c.muted, 14));
    connect(favBtn, &QPushButton::clicked, this, [this, track]() {
        m_playlists->toggleFavorite(track);
    });
    h->addWidget(favBtn);

    return row;
}

void SearchSlideDrawer::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    m_titleLabel->setStyleSheet(QStringLiteral("color: %1;").arg(c.ink.name()));
    m_closeBtn->setIcon(Icons::icon(AppIcon::Close, c.muted, 15));
    m_onlineStatLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 12px; font-weight: 600;").arg(c.muted.name()));
    m_grip->setState(m_open, isOnlineMode());
    m_modeSwitch->update();
    updateProviderButtons();
    refreshLoginState();
    refreshLocalResults();
    rebuildOnlineResults();
    update();
}

void SearchSlideDrawer::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRect cardRect(kGripWidth, 0, width() - kGripWidth, height());
    Wallpaper::glass(this, p, cardRect, 0, 24);
    p.setPen(QPen(c.border, 1.0));
    p.drawLine(cardRect.topLeft(), cardRect.bottomLeft());
}
