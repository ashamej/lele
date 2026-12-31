#include "ui/theme/wallpaper.h"
#include "topbar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>

#include "ui/widgets/icons.h"

PaletteDotButton::PaletteDotButton(ClashPalette id, QWidget *parent)
    : QWidget(parent)
    , m_id(id)
{
    setFixedSize(26, 26);
    setCursor(Qt::PointingHandCursor);
    const ThemeColors meta = ThemeManager::colorsFor(id, false);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(meta.name);
    setToolTip(QStringLiteral("切换至「%1」（圆形波纹扩散）").arg(meta.name));
}

void PaletteDotButton::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Space)
        emit selected(m_id, mapToGlobal(rect().center()));
    else
        QWidget::keyPressEvent(event);
}

void PaletteDotButton::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) return;
    emit selected(m_id, mapToGlobal(rect().center()));
}

void PaletteDotButton::enterEvent(QEnterEvent *)
{
    m_hovered = true;
    update();
}

void PaletteDotButton::leaveEvent(QEvent *)
{
    m_hovered = false;
    update();
}

void PaletteDotButton::paintEvent(QPaintEvent *)
{
    const ThemeColors &cur = ThemeManager::instance().palette();
    const ThemeColors target = ThemeManager::colorsFor(m_id, cur.dark);
    const bool active = (cur.id == m_id);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    if (active || hasFocus()) {
        p.setPen(QPen(hasFocus() ? cur.primary : cur.ink, 1.8));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(width() / 2.0, height() / 2.0), 11.4, 11.4);
    }

    const qreal r = m_hovered ? 9.5 : 8.5;
    const QRectF circle(width() / 2.0 - r, height() / 2.0 - r, r * 2.0, r * 2.0);
    QPainterPath clip;
    clip.addEllipse(circle);
    p.setClipPath(clip);

    p.fillRect(circle, target.previewPrimary);
    QPainterPath half;
    half.moveTo(circle.right(), circle.top());
    half.lineTo(circle.right(), circle.bottom());
    half.lineTo(circle.left(), circle.bottom());
    half.closeSubpath();
    p.fillPath(half, target.previewClash);
}

TopBarWidget::TopBarWidget(QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(68);

    auto *h = new QHBoxLayout(this);
    h->setContentsMargins(24, 0, 24, 0);
    h->setSpacing(12);

    m_back = new QPushButton(this);
    m_forward = new QPushButton(this);
    for (auto *button : {m_back, m_forward}) {
        button->setFixedSize(32, 32);
        button->setCursor(Qt::PointingHandCursor);
        h->addWidget(button);
    }
    m_back->setToolTip(QStringLiteral("后退"));
    m_forward->setToolTip(QStringLiteral("前进"));
    connect(m_back, &QPushButton::clicked, this, &TopBarWidget::backRequested);
    connect(m_forward, &QPushButton::clicked, this, &TopBarWidget::forwardRequested);

    // 列表/网格切换盒
    m_viewBox = new QWidget(this);
    m_viewBox->setFixedHeight(40);
    auto *vb = new QHBoxLayout(m_viewBox);
    vb->setContentsMargins(4, 4, 4, 4);
    vb->setSpacing(2);
    m_listBtn = new QPushButton(m_viewBox);
    m_gridBtn = new QPushButton(m_viewBox);
    m_listBtn->setFixedSize(30, 30);
    m_gridBtn->setFixedSize(30, 30);
    m_listBtn->setCursor(Qt::PointingHandCursor);
    m_gridBtn->setCursor(Qt::PointingHandCursor);
    m_listBtn->setToolTip(QStringLiteral("列表视图"));
    m_gridBtn->setToolTip(QStringLiteral("专辑封面网格"));
    connect(m_listBtn, &QPushButton::clicked, this, [this]() { setGridMode(false); emit viewModeChanged(false); });
    connect(m_gridBtn, &QPushButton::clicked, this, [this]() { setGridMode(true); emit viewModeChanged(true); });
    vb->addWidget(m_listBtn);
    vb->addWidget(m_gridBtn);
    h->addWidget(m_viewBox);

    // 三套撞色圆点切换器
    m_dotsBox = new QWidget(this);
    auto *db = new QHBoxLayout(m_dotsBox);
    db->setContentsMargins(8, 4, 8, 4);
    db->setSpacing(4);
    for (ClashPalette pid : ThemeManager::allPalettes()) {
        auto *dot = new PaletteDotButton(pid, m_dotsBox);
        connect(dot, &PaletteDotButton::selected, this, &TopBarWidget::paletteSwitchRequested);
        db->addWidget(dot);
    }
    h->addWidget(m_dotsBox);

    // 深浅快速切换圆钮（触发由点到面波纹）
    m_darkBtn = new QPushButton(this);
    m_darkBtn->setFixedSize(38, 38);
    m_darkBtn->setCursor(Qt::PointingHandCursor);
    m_darkBtn->setToolTip(QStringLiteral("快速切换深浅主题（圆形波纹扩散）"));
    connect(m_darkBtn, &QPushButton::clicked, this, [this]() {
        emit darkToggleRequested(m_darkBtn->mapToGlobal(m_darkBtn->rect().center()));
    });
    h->addWidget(m_darkBtn);

    m_wallpaper = new QPushButton(QStringLiteral(" 壁纸"), this);
    m_wallpaper->setObjectName("softPrimaryBtn");
    m_wallpaper->setFixedHeight(38);
    m_wallpaper->setCursor(Qt::PointingHandCursor);
    m_wallpaper->setToolTip(QStringLiteral("外观与壁纸"));
    connect(m_wallpaper, &QPushButton::clicked, this, &TopBarWidget::appearanceRequested);
    h->addWidget(m_wallpaper);

    // 固定搜索入口，展开时保留位置
    m_drawerBtn = new QPushButton(QStringLiteral("  搜索音乐"), this);
    m_drawerBtn->setFixedHeight(38);
    m_drawerBtn->setCursor(Qt::PointingHandCursor);
    m_drawerBtn->setToolTip(QStringLiteral("展开/收起右侧搜索抽屉 (Ctrl+K)"));
    connect(m_drawerBtn, &QPushButton::clicked, this, &TopBarWidget::drawerToggleRequested);
    m_drawerBtn->setFixedWidth(268);
    m_searchHint = new QLabel(QStringLiteral("Ctrl+K"), m_drawerBtn);
    m_searchHint->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_searchHint->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    auto *hintLayout = new QHBoxLayout(m_drawerBtn);
    hintLayout->setContentsMargins(0, 0, 14, 0);
    hintLayout->addWidget(m_searchHint);
    h->insertWidget(2, m_drawerBtn);
    h->insertStretch(3);
    QWidget::setTabOrder(m_forward, m_drawerBtn);
    QWidget::setTabOrder(m_drawerBtn, m_listBtn);

    applyTheme();
}

void TopBarWidget::setHistoryEnabled(bool back, bool forward)
{
    m_back->setEnabled(back);
    m_forward->setEnabled(forward);
}

void TopBarWidget::setShowViewToggle(bool show)
{
    m_viewBox->setVisible(show);
}

void TopBarWidget::setGridMode(bool grid)
{
    m_gridMode = grid;
    applyTheme();
}

void TopBarWidget::setDrawerOpen(bool open)
{
    if (m_drawerOpen == open) return;
    m_drawerOpen = open;
    applyTheme();
}

void TopBarWidget::applyTheme()
{
    const ThemeColors &c = ThemeManager::instance().palette();
    const QString bStr = QStringLiteral("rgba(%1,%2,%3,%4)")
                             .arg(c.border.red()).arg(c.border.green())
                             .arg(c.border.blue()).arg(c.border.alpha());
    const QString pSoft = QStringLiteral("rgba(%1,%2,%3,%4)")
                              .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                              .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha());

    m_back->setIcon(Icons::icon(AppIcon::ChevronLeft, c.ink, 18));
    m_forward->setIcon(Icons::icon(AppIcon::ChevronRight, c.ink, 18));
    for (auto *button : {m_back, m_forward, m_darkBtn})
        button->setStyleSheet(
            QStringLiteral("QPushButton { border: none; border-radius: 10px; } "
                           "QPushButton:hover { background: %1; } QPushButton:focus { border: 1px solid %2; }")
                .arg(c.surfaceAlt.name(), c.primary.name()));

    m_viewBox->setStyleSheet(
        QStringLiteral("background: %1; border: 1px solid %2; border-radius: 10px;").arg(Wallpaper::tint(), bStr));
    m_listBtn->setIcon(Icons::icon(AppIcon::List, !m_gridMode ? c.primary : c.muted, 16));
    m_listBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; border: none; border-radius: 7px; } QPushButton:focus { border: 1px solid palette(text); }")
            .arg(!m_gridMode ? pSoft : QStringLiteral("transparent")));
    m_gridBtn->setIcon(Icons::icon(AppIcon::Grid, m_gridMode ? c.primary : c.muted, 16));
    m_gridBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; border: none; border-radius: 7px; } QPushButton:focus { border: 1px solid palette(text); }")
            .arg(m_gridMode ? pSoft : QStringLiteral("transparent")));

    m_wallpaper->setIcon(Icons::icon(AppIcon::Sparkle, c.primary, 16));
    m_darkBtn->setIcon(Icons::icon(c.dark ? AppIcon::Sun : AppIcon::Moon, c.ink, 18));
    m_searchHint->setStyleSheet(
        QStringLiteral("color: %1; font-size: 12px;").arg(c.muted.name()));
    m_drawerBtn->setIcon(Icons::icon(AppIcon::Search, m_drawerOpen ? c.primary : c.muted, 16));
    m_drawerBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 10px; "
                       "padding: 0 14px; font-size: 13px; text-align: left; } "
                       "QPushButton:hover, QPushButton:focus { border-color: %4; color: %4; }")
            .arg(Wallpaper::tint(), m_drawerOpen ? c.primary.name() : c.muted.name(),
                 m_drawerOpen ? c.primary.name() : bStr, c.primary.name()));

    for (auto *dot : m_dotsBox->findChildren<PaletteDotButton *>())
        dot->update();
    update();
}

void TopBarWidget::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    Wallpaper::glass(this, p, rect(), 0, -9);
    p.setPen(QPen(c.border, 1.0));
    p.drawLine(rect().bottomLeft(), rect().bottomRight());
}
