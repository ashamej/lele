#include "rippleoverlay.h"

#include <QEasingCurve>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QtMath>
#include <algorithm>

#include "ui/theme/thememanager.h"

RippleTransitionOverlay::RippleTransitionOverlay(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    hide();

    m_anim = new QVariantAnimation(this);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_progress = v.toReal();
        update();
    });
    connect(m_anim, &QVariantAnimation::finished, this, [this]() {
        m_active = false;
        m_oldSnapshot = QPixmap();
        hide();
        emit finished();
    });
}

qreal RippleTransitionOverlay::computeMaxRadius(const QSize &size, const QPoint &origin) const
{
    const QPoint corners[4]{
        QPoint(0, 0),
        QPoint(size.width(), 0),
        QPoint(0, size.height()),
        QPoint(size.width(), size.height()),
    };
    qreal maxDist = 0.0;
    for (const QPoint &c : corners) {
        const qreal dx = qreal(c.x() - origin.x());
        const qreal dy = qreal(c.y() - origin.y());
        maxDist = std::max(maxDist, std::sqrt(dx * dx + dy * dy));
    }
    return maxDist + 16.0;
}

void RippleTransitionOverlay::prepareCover(QWidget *hostWindow,
                                           const QPoint &originInHost,
                                           const QPixmap &oldSnapshot)
{
    if (!hostWindow || oldSnapshot.isNull())
        return;
    if (parentWidget() != hostWindow)
        setParent(hostWindow);

    m_anim->stop();
    m_oldSnapshot = oldSnapshot;
    m_origin = originInHost;
    setGeometry(hostWindow->rect());
    m_maxRadius = computeMaxRadius(hostWindow->size(), originInHost);
    m_progress = 0.0;
    m_active = true;
    raise();
    show();
    repaint();
}

void RippleTransitionOverlay::beginReveal(int durationMs)
{
    if (!m_active || m_oldSnapshot.isNull())
        return;
    raise();
    m_anim->setDuration(qMax(180, durationMs));
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->start();
}

void RippleTransitionOverlay::setProgressForVerify(QWidget *hostWindow,
                                                   const QPixmap &oldSnapshot,
                                                   const QPoint &originInHost,
                                                   qreal progress)
{
    if (!hostWindow || oldSnapshot.isNull())
        return;
    if (parentWidget() != hostWindow)
        setParent(hostWindow);
    m_anim->stop();
    m_oldSnapshot = oldSnapshot;
    m_origin = originInHost;
    setGeometry(hostWindow->rect());
    m_maxRadius = computeMaxRadius(hostWindow->size(), originInHost);
    m_progress = qBound(0.0, progress, 1.0);
    m_active = true;
    raise();
    show();
    repaint();
}

void RippleTransitionOverlay::clearOverlay()
{
    m_anim->stop();
    m_active = false;
    m_oldSnapshot = QPixmap();
    hide();
}

void RippleTransitionOverlay::paintEvent(QPaintEvent *)
{
    if (m_oldSnapshot.isNull())
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal radius = m_maxRadius * m_progress;

    QPainterPath clipPath;
    clipPath.setFillRule(Qt::OddEvenFill);
    clipPath.addRect(rect());
    if (radius > 0.5)
        clipPath.addEllipse(QPointF(m_origin), radius, radius);

    p.save();
    p.setClipPath(clipPath);
    p.drawPixmap(rect(), m_oldSnapshot);
    p.restore();

    if (radius > 2.0 && m_progress < 0.995) {
        const qreal fade = 1.0 - m_progress * 0.65;
        const ThemeColors &c = ThemeManager::instance().palette();

        QColor clashRing = c.clash;
        clashRing.setAlpha(int(210 * fade));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(clashRing, 3.2));
        p.drawEllipse(QPointF(m_origin), radius, radius);

        QColor primaryRing = c.primary;
        primaryRing.setAlpha(int(120 * fade));
        p.setPen(QPen(primaryRing, 6.0));
        p.drawEllipse(QPointF(m_origin), radius + 4.5, radius + 4.5);
    }
}
