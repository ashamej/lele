#include "icons.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace Icons {

QPixmap pixmap(AppIcon type, const QColor &color, int size, qreal dpr)
{
    const int px = qMax(1, int(size * dpr));
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(size / 24.0, size / 24.0);

    QPen pen(color, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (type) {
    case AppIcon::Play: {
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        QPainterPath path;
        path.moveTo(7.5, 5.2);
        path.lineTo(19.0, 12.0);
        path.lineTo(7.5, 18.8);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case AppIcon::Pause: {
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawRoundedRect(QRectF(6.5, 5.0, 4.0, 14.0), 1.4, 1.4);
        p.drawRoundedRect(QRectF(13.5, 5.0, 4.0, 14.0), 1.4, 1.4);
        break;
    }
    case AppIcon::Prev: {
        p.drawLine(QPointF(6.5, 6.0), QPointF(6.5, 18.0));
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        QPainterPath path;
        path.moveTo(18.0, 6.0);
        path.lineTo(9.0, 12.0);
        path.lineTo(18.0, 18.0);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case AppIcon::Next: {
        p.drawLine(QPointF(17.5, 6.0), QPointF(17.5, 18.0));
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        QPainterPath path;
        path.moveTo(6.0, 6.0);
        path.lineTo(15.0, 12.0);
        path.lineTo(6.0, 18.0);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case AppIcon::Heart:
    case AppIcon::HeartFilled: {
        QPainterPath h;
        h.moveTo(12, 20.2);
        h.cubicTo(6.5, 16.2, 3.2, 12.8, 3.2, 8.9);
        h.cubicTo(3.2, 6.0, 5.5, 4.0, 8.1, 4.0);
        h.cubicTo(9.9, 4.0, 11.2, 4.9, 12.0, 6.3);
        h.cubicTo(12.8, 4.9, 14.1, 4.0, 15.9, 4.0);
        h.cubicTo(18.5, 4.0, 20.8, 6.0, 20.8, 8.9);
        h.cubicTo(20.8, 12.8, 17.5, 16.2, 12.0, 20.2);
        if (type == AppIcon::HeartFilled) {
            p.setPen(Qt::NoPen);
            p.setBrush(color);
        }
        p.drawPath(h);
        break;
    }
    case AppIcon::Search:
        p.drawEllipse(QPointF(11.0, 11.0), 6.2, 6.2);
        p.drawLine(QPointF(15.6, 15.6), QPointF(20.0, 20.0));
        break;
    case AppIcon::Sun: {
        p.drawEllipse(QPointF(12.0, 12.0), 4.0, 4.0);
        for (int i = 0; i < 8; ++i) {
            const qreal a = i * M_PI / 4.0;
            p.drawLine(QPointF(12 + 7.2 * qCos(a), 12 + 7.2 * qSin(a)),
                       QPointF(12 + 9.4 * qCos(a), 12 + 9.4 * qSin(a)));
        }
        break;
    }
    case AppIcon::Moon: {
        QPainterPath m;
        m.moveTo(19.2, 14.5);
        m.cubicTo(17.8, 15.1, 16.2, 15.2, 14.6, 14.6);
        m.cubicTo(10.8, 13.1, 9.0, 8.8, 10.5, 5.0);
        m.cubicTo(10.8, 4.3, 11.1, 3.7, 11.6, 3.2);
        m.cubicTo(7.4, 3.6, 4.2, 7.1, 4.2, 11.5);
        m.cubicTo(4.2, 16.2, 8.0, 20.0, 12.7, 20.0);
        m.cubicTo(15.9, 20.0, 18.7, 18.0, 19.8, 15.1);
        p.drawPath(m);
        break;
    }
    case AppIcon::Library:
        p.drawRoundedRect(QRectF(4.0, 4.5, 16.0, 15.0), 3.0, 3.0);
        p.drawLine(QPointF(9.0, 4.5), QPointF(9.0, 19.5));
        p.drawLine(QPointF(12.5, 10.0), QPointF(16.5, 10.0));
        p.drawLine(QPointF(12.5, 14.0), QPointF(15.5, 14.0));
        break;
    case AppIcon::Discover: {
        p.drawEllipse(QPointF(12, 12), 8.5, 8.5);
        QPainterPath d;
        d.moveTo(15.8, 8.2);
        d.lineTo(13.8, 13.8);
        d.lineTo(8.2, 15.8);
        d.lineTo(10.2, 10.2);
        d.closeSubpath();
        p.drawPath(d);
        break;
    }
    case AppIcon::Clock:
        p.drawEllipse(QPointF(12, 12), 8.5, 8.5);
        p.drawLine(QPointF(12, 7.2), QPointF(12, 12.2));
        p.drawLine(QPointF(12, 12.2), QPointF(15.5, 14.2));
        break;
    case AppIcon::Plus:
        p.drawLine(QPointF(12, 5.5), QPointF(12, 18.5));
        p.drawLine(QPointF(5.5, 12), QPointF(18.5, 12));
        break;
    case AppIcon::Folder: {
        QPainterPath f;
        f.moveTo(3.5, 7.5);
        f.lineTo(9.0, 7.5);
        f.lineTo(11.0, 9.5);
        f.lineTo(20.5, 9.5);
        f.lineTo(20.5, 18.5);
        f.lineTo(3.5, 18.5);
        f.closeSubpath();
        p.drawPath(f);
        p.drawLine(QPointF(12, 12.0), QPointF(12, 16.0));
        p.drawLine(QPointF(10, 14.0), QPointF(14, 14.0));
        break;
    }
    case AppIcon::File:
        p.drawRoundedRect(QRectF(5.5, 3.8, 13.0, 16.4), 2.2, 2.2);
        p.drawLine(QPointF(12, 9.5), QPointF(12, 15.0));
        p.drawLine(QPointF(9.2, 12.2), QPointF(14.8, 12.2));
        break;
    case AppIcon::Refresh:
        p.drawArc(QRectF(4.5, 4.5, 15.0, 15.0), 40 * 16, 280 * 16);
        p.drawLine(QPointF(16.0, 5.0), QPointF(19.5, 6.2));
        p.drawLine(QPointF(19.5, 6.2), QPointF(18.2, 9.6));
        break;
    case AppIcon::List:
        p.drawLine(QPointF(5, 7), QPointF(19, 7));
        p.drawLine(QPointF(5, 12), QPointF(19, 12));
        p.drawLine(QPointF(5, 17), QPointF(19, 17));
        break;
    case AppIcon::Grid:
        p.drawRoundedRect(QRectF(4.5, 4.5, 6.0, 6.0), 1.5, 1.5);
        p.drawRoundedRect(QRectF(13.5, 4.5, 6.0, 6.0), 1.5, 1.5);
        p.drawRoundedRect(QRectF(4.5, 13.5, 6.0, 6.0), 1.5, 1.5);
        p.drawRoundedRect(QRectF(13.5, 13.5, 6.0, 6.0), 1.5, 1.5);
        break;
    case AppIcon::Queue:
        p.drawLine(QPointF(4.5, 7.0), QPointF(16.0, 7.0));
        p.drawLine(QPointF(4.5, 12.0), QPointF(16.0, 12.0));
        p.drawLine(QPointF(4.5, 17.0), QPointF(11.5, 17.0));
        p.drawLine(QPointF(17.5, 13.5), QPointF(17.5, 19.0));
        p.drawLine(QPointF(14.8, 16.2), QPointF(20.2, 16.2));
        break;
    case AppIcon::Lyrics:
        p.drawRoundedRect(QRectF(8.5, 3.8, 7.0, 10.5), 3.5, 3.5);
        p.drawArc(QRectF(6.0, 8.5, 12.0, 8.2), 180 * 16, 180 * 16);
        p.drawLine(QPointF(12, 16.8), QPointF(12, 20.2));
        p.drawLine(QPointF(8.8, 20.2), QPointF(15.2, 20.2));
        break;
    case AppIcon::Volume: {
        QPainterPath s;
        s.moveTo(4.5, 9.5);
        s.lineTo(8.5, 9.5);
        s.lineTo(13.0, 5.5);
        s.lineTo(13.0, 18.5);
        s.lineTo(8.5, 14.5);
        s.lineTo(4.5, 14.5);
        s.closeSubpath();
        p.drawPath(s);
        p.drawArc(QRectF(13.0, 8.2, 5.5, 7.6), -55 * 16, 110 * 16);
        break;
    }
    case AppIcon::Mute: {
        QPainterPath s;
        s.moveTo(4.5, 9.5);
        s.lineTo(8.5, 9.5);
        s.lineTo(13.0, 5.5);
        s.lineTo(13.0, 18.5);
        s.lineTo(8.5, 14.5);
        s.lineTo(4.5, 14.5);
        s.closeSubpath();
        p.drawPath(s);
        p.drawLine(QPointF(16.0, 9.2), QPointF(20.5, 14.8));
        p.drawLine(QPointF(20.5, 9.2), QPointF(16.0, 14.8));
        break;
    }
    case AppIcon::Repeat:
    case AppIcon::RepeatOne:
        p.drawLine(QPointF(5.0, 8.0), QPointF(18.5, 8.0));
        p.drawLine(QPointF(15.8, 5.2), QPointF(18.8, 8.0));
        p.drawLine(QPointF(15.8, 10.8), QPointF(18.8, 8.0));
        p.drawLine(QPointF(19.0, 16.0), QPointF(5.5, 16.0));
        p.drawLine(QPointF(8.2, 13.2), QPointF(5.2, 16.0));
        p.drawLine(QPointF(8.2, 18.8), QPointF(5.2, 16.0));
        if (type == AppIcon::RepeatOne) {
            QFont f = p.font();
            f.setBold(true);
            f.setPixelSize(9);
            p.setFont(f);
            p.drawText(QRectF(8, 8, 8, 8), Qt::AlignCenter, QStringLiteral("1"));
        }
        break;
    case AppIcon::Shuffle:
        p.drawLine(QPointF(4.5, 7.5), QPointF(9.0, 7.5));
        p.drawLine(QPointF(9.0, 7.5), QPointF(15.0, 16.5));
        p.drawLine(QPointF(15.0, 16.5), QPointF(19.5, 16.5));
        p.drawLine(QPointF(4.5, 16.5), QPointF(9.0, 16.5));
        p.drawLine(QPointF(9.0, 16.5), QPointF(15.0, 7.5));
        p.drawLine(QPointF(15.0, 7.5), QPointF(19.5, 7.5));
        p.drawLine(QPointF(17.5, 5.5), QPointF(19.8, 7.5));
        p.drawLine(QPointF(17.5, 18.5), QPointF(19.8, 16.5));
        break;
    case AppIcon::ChevronLeft:
        p.drawLine(QPointF(15.0, 5.8), QPointF(8.8, 12.0));
        p.drawLine(QPointF(8.8, 12.0), QPointF(15.0, 18.2));
        break;
    case AppIcon::ChevronRight:
        p.drawLine(QPointF(9.0, 5.8), QPointF(15.2, 12.0));
        p.drawLine(QPointF(15.2, 12.0), QPointF(9.0, 18.2));
        break;
    case AppIcon::ChevronDown:
        p.drawLine(QPointF(5.8, 9.0), QPointF(12.0, 15.2));
        p.drawLine(QPointF(12.0, 15.2), QPointF(18.2, 9.0));
        break;
    case AppIcon::Key:
        p.drawEllipse(QPointF(8.5, 12.0), 4.0, 4.0);
        p.drawLine(QPointF(12.5, 12.0), QPointF(20.0, 12.0));
        p.drawLine(QPointF(17.5, 12.0), QPointF(17.5, 15.5));
        break;
    case AppIcon::Trash:
        p.drawLine(QPointF(4.8, 7.0), QPointF(19.2, 7.0));
        p.drawRoundedRect(QRectF(7.0, 7.0, 10.0, 12.5), 2.0, 2.0);
        p.drawLine(QPointF(9.5, 4.5), QPointF(14.5, 4.5));
        break;
    case AppIcon::Edit: {
        QPainterPath e;
        e.moveTo(5.0, 19.0);
        e.lineTo(6.2, 14.5);
        e.lineTo(15.8, 4.9);
        e.lineTo(19.1, 8.2);
        e.lineTo(9.5, 17.8);
        e.closeSubpath();
        p.drawPath(e);
        break;
    }
    case AppIcon::Close:
        p.drawLine(QPointF(6.5, 6.5), QPointF(17.5, 17.5));
        p.drawLine(QPointF(17.5, 6.5), QPointF(6.5, 17.5));
        break;
    case AppIcon::ArrowUp:
        p.drawLine(QPointF(12, 19), QPointF(12, 5));
        p.drawLine(QPointF(7, 10), QPointF(12, 5));
        p.drawLine(QPointF(17, 10), QPointF(12, 5));
        break;
    case AppIcon::ArrowDown:
        p.drawLine(QPointF(12, 5), QPointF(12, 19));
        p.drawLine(QPointF(7, 14), QPointF(12, 19));
        p.drawLine(QPointF(17, 14), QPointF(12, 19));
        break;
    case AppIcon::Sparkle: {
        QPainterPath sp;
        sp.moveTo(12, 3.5);
        sp.quadTo(12.5, 11.5, 20.5, 12);
        sp.quadTo(12.5, 12.5, 12, 20.5);
        sp.quadTo(11.5, 12.5, 3.5, 12);
        sp.quadTo(11.5, 11.5, 12, 3.5);
        sp.closeSubpath();
        p.drawPath(sp);
        break;
    }
    }

    return pm;
}

QIcon icon(AppIcon type, const QColor &color, int size)
{
    return QIcon(pixmap(type, color, size));
}

} // namespace Icons
