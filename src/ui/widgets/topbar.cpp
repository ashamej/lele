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
    setToolTip(QStringLiteral("切换至「%1」（圆形波纹扩散）").arg(meta.name));
}

void PaletteDotButton::mousePressEvent(QMouseEvent *)
{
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

    if (active) {
        p.setPen(QPen(cur.ink, 1.8));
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

    m_titleLabel = new QLabel(QStringLiteral("本地曲库"), this);
    QFont tf = m_titleLabel->font();
    tf.setPixelSize(22);
    tf.setBold(true);
    m_titleLabel->setFont(tf);
    h->addWidget(m_titleLabel);

    m_badgeLabel = new QLabel(QStringLiteral("0"), this);
    m_badgeLabel->setAlignment(Qt::AlignCenter);
    h->addWidget(m_badgeLabel);
    h->addStretch();

    // 列表/网格切换盒
    m_viewBox = new QWidget(this);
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

    // 右侧抽屉触发胶囊
    m_drawerBtn = new QPushButton(QStringLiteral(" 搜索"), this);
    m_drawerBtn->setFixedHeight(38);
    m_drawerBtn->setCursor(Qt::PointingHandCursor);
    m_drawerBtn->setToolTip(QStringLiteral("展开/收起右侧搜索抽屉 (Ctrl+K)"));
    connect(m_drawerBtn, &QPushButton::clicked, this, &TopBarWidget::drawerToggleRequested);
    h->addWidget(m_drawerBtn);

    applyTheme();
}

void TopBarWidget::setTitle(const QString &title, int badgeCount)
{
    m_titleLabel->setText(title);
    if (badgeCount >= 0) {
        m_badgeLabel->setText(QString::number(badgeCount));
        m_badgeLabel->show();
    } else {
        m_badgeLabel->hide();
    }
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

    m_titleLabel->setStyleSheet(QStringLiteral("color: %1;").arg(c.ink.name()));
    m_badgeLabel->setStyleSheet(
        QStringLiteral("background: %1; color: %2; border-radius: 10px; padding: 2px 9px; "
                       "font-size: 12px; font-weight: 700;")
            .arg(pSoft, c.primary.name()));

    m_viewBox->setStyleSheet(
        QStringLiteral("background: %1; border: 1px solid %2; border-radius: 13px;").arg(c.surface.name(), bStr));
    m_listBtn->setIcon(Icons::icon(AppIcon::List, !m_gridMode ? c.primary : c.muted, 16));
    m_listBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; border: none; border-radius: 9px; }")
            .arg(!m_gridMode ? pSoft : QStringLiteral("transparent")));
    m_gridBtn->setIcon(Icons::icon(AppIcon::Grid, m_gridMode ? c.primary : c.muted, 16));
    m_gridBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; border: none; border-radius: 9px; }")
            .arg(m_gridMode ? pSoft : QStringLiteral("transparent")));

    m_dotsBox->setStyleSheet(
        QStringLiteral("background: %1; border: 1px solid %2; border-radius: 18px;").arg(c.surface.name(), bStr));

    m_darkBtn->setIcon(Icons::icon(c.dark ? AppIcon::Sun : AppIcon::Moon, c.ink, 17));
    m_darkBtn->setStyleSheet(
        QStringLiteral("QPushButton { background: %1; border: 1px solid %2; border-radius: 19px; } "
                       "QPushButton:hover { border-color: %3; }")
            .arg(c.surface.name(), bStr, c.clash.name()));

    if (m_drawerOpen) {
        m_drawerBtn->setIcon(Icons::icon(AppIcon::Search, c.onClash, 15));
        m_drawerBtn->setStyleSheet(
            QStringLiteral("QPushButton { background: %1; color: %2; border: none; border-radius: 19px; "
                           "padding: 0 16px; font-size: 13px; font-weight: 700; }")
                .arg(c.clash.name(), c.onClash.name()));
    } else {
        m_drawerBtn->setIcon(Icons::icon(AppIcon::Search, c.ink, 15));
        m_drawerBtn->setStyleSheet(
            QStringLiteral("QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 19px; "
                           "padding: 0 16px; font-size: 13px; font-weight: 600; } "
                           "QPushButton:hover { border-color: %4; color: %4; }")
                .arg(c.surface.name(), c.ink.name(), bStr, c.primary.name()));
    }

    for (auto *dot : m_dotsBox->findChildren<PaletteDotButton *>())
        dot->update();
    update();
}

void TopBarWidget::paintEvent(QPaintEvent *)
{
    const ThemeColors &c = ThemeManager::instance().palette();
    QPainter p(this);
    p.fillRect(rect(), c.canvas);
    p.setPen(QPen(c.border, 1.0));
    p.drawLine(rect().bottomLeft(), rect().bottomRight());
}
