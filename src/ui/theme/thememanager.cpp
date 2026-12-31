#include "thememanager.h"

#include <QCryptographicHash>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <algorithm>

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    rebuild();
}

ThemeManager &ThemeManager::instance()
{
    static ThemeManager s_instance;
    return s_instance;
}

QVector<ClashPalette> ThemeManager::allPalettes()
{
    return {
        ClashPalette::MintPersimmon,
        ClashPalette::UltramarineLime,
        ClashPalette::SeaSaltApricot,
    };
}

ThemeColors ThemeManager::colorsFor(ClashPalette id, bool dark)
{
    ThemeColors c;
    c.id = id;
    c.dark = dark;

    if (id == ClashPalette::MintPersimmon) {
        c.key = QStringLiteral("mint");
        c.name = QStringLiteral("薄荷瓷白 × 珊瑚柿红");
        c.shortName = QStringLiteral("薄荷柿红");
        if (!dark) {
            c.canvas = QColor("#F5FAF8");
            c.surface = QColor("#FFFFFF");
            c.surfaceAlt = QColor("#E9F3EF");
            c.hover = QColor("#DCEEE7");
            c.border = QColor(19, 42, 46, 24);
            c.ink = QColor("#142D29");
            c.muted = QColor("#527075");
            c.primary = QColor("#007962");
            c.primarySoft = QColor(17, 173, 142, 30);
            c.onPrimary = QColor("#FFFFFF");
            c.clash = QColor("#FF6045");
            c.clashSoft = QColor(255, 96, 69, 30);
            c.onClash = QColor("#2D1915");
            c.highlight = QColor("#F4C430");
            c.vinyl = QColor("#162E33");
        } else {
            c.canvas = QColor("#101B1B");
            c.surface = QColor("#182827");
            c.surfaceAlt = QColor("#1D373D");
            c.hover = QColor("#24434A");
            c.border = QColor(236, 247, 244, 28);
            c.ink = QColor("#ECF7F4");
            c.muted = QColor("#8FB3B0");
            c.primary = QColor("#2DD4BF");
            c.primarySoft = QColor(45, 212, 191, 42);
            c.onPrimary = QColor("#08221E");
            c.clash = QColor("#FF6B4A");
            c.clashSoft = QColor(255, 107, 74, 42);
            c.onClash = QColor("#2D1915");
            c.highlight = QColor("#FACC15");
            c.vinyl = QColor("#091518");
        }
    } else if (id == ClashPalette::UltramarineLime) {
        c.key = QStringLiteral("ultramarine");
        c.name = QStringLiteral("奶霜米白 × 群青青柠");
        c.shortName = QStringLiteral("群青青柠");
        if (!dark) {
            c.canvas = QColor("#F8F8F3");
            c.surface = QColor("#FFFFFF");
            c.surfaceAlt = QColor("#EDEFF8");
            c.hover = QColor("#E2E6F7");
            c.border = QColor(20, 27, 52, 24);
            c.ink = QColor("#202746");
            c.muted = QColor("#555F7A");
            c.primary = QColor("#354DD4");
            c.primarySoft = QColor(53, 77, 212, 26);
            c.onPrimary = QColor("#FFFFFF");
            c.clash = QColor("#C7EC52");
            c.clashSoft = QColor(191, 230, 34, 62);
            c.onClash = QColor("#202746");
            c.highlight = QColor("#FF5E84");
            c.vinyl = QColor("#182040");
        } else {
            c.canvas = QColor("#121522");
            c.surface = QColor("#192038");
            c.surfaceAlt = QColor("#232C4A");
            c.hover = QColor("#2C375B");
            c.border = QColor(242, 244, 255, 30);
            c.ink = QColor("#F2F4FF");
            c.muted = QColor("#9AA5C7");
            c.primary = QColor("#89A4FF");
            c.primarySoft = QColor(137, 164, 255, 36);
            c.onPrimary = QColor("#0B1126");
            c.clash = QColor("#D4F542");
            c.clashSoft = QColor(212, 245, 66, 44);
            c.onClash = QColor("#121522");
            c.highlight = QColor("#FF7A99");
            c.vinyl = QColor("#0D1224");
        }
    } else {
        c.key = QStringLiteral("seasalt");
        c.name = QStringLiteral("海盐冰蓝 × 蜜桃杏橙");
        c.shortName = QStringLiteral("海盐蜜桃");
        if (!dark) {
            c.canvas = QColor("#F3F8FB");
            c.surface = QColor("#FFFFFF");
            c.surfaceAlt = QColor("#E4EFF7");
            c.hover = QColor("#D8E7F2");
            c.border = QColor(23, 34, 51, 24);
            c.ink = QColor("#192F42");
            c.muted = QColor("#536880");
            c.primary = QColor("#086CA2");
            c.primarySoft = QColor(41, 136, 191, 28);
            c.onPrimary = QColor("#FFFFFF");
            c.clash = QColor("#FF986B");
            c.clashSoft = QColor(255, 152, 107, 34);
            c.onClash = QColor("#2D1915");
            c.highlight = QColor("#10B981");
            c.vinyl = QColor("#162436");
        } else {
            c.canvas = QColor("#111A25");
            c.surface = QColor("#172436");
            c.surfaceAlt = QColor("#21324A");
            c.hover = QColor("#2A3F5B");
            c.border = QColor(238, 246, 252, 30);
            c.ink = QColor("#EEF6FC");
            c.muted = QColor("#92ADC4");
            c.primary = QColor("#38BDF8");
            c.primarySoft = QColor(56, 189, 248, 42);
            c.onPrimary = QColor("#091E2E");
            c.clash = QColor("#FF865E");
            c.clashSoft = QColor(255, 134, 94, 42);
            c.onClash = QColor("#111A25");
            c.highlight = QColor("#34D399");
            c.vinyl = QColor("#0A121D");
        }
    }

    c.previewPrimary = c.primary;
    c.previewClash = c.clash;
    return c;
}

void ThemeManager::loadFromSettings()
{
    QSettings settings;
    const QString key = settings.value(QStringLiteral("ui/palette"), QStringLiteral("mint")).toString();
    m_dark = settings.value(QStringLiteral("ui/dark"), false).toBool();
    if (key == QLatin1String("ultramarine"))
        m_paletteId = ClashPalette::UltramarineLime;
    else if (key == QLatin1String("seasalt"))
        m_paletteId = ClashPalette::SeaSaltApricot;
    else
        m_paletteId = ClashPalette::MintPersimmon;
    rebuild();
}

void ThemeManager::setPalette(ClashPalette id, bool persist)
{
    if (m_paletteId == id)
        return;
    m_paletteId = id;
    rebuild();
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("ui/palette"), m_colors.key);
    }
    emit themeChanged();
}

void ThemeManager::setDark(bool dark, bool persist)
{
    if (m_dark == dark)
        return;
    m_dark = dark;
    rebuild();
    if (persist) {
        QSettings settings;
        settings.setValue(QStringLiteral("ui/dark"), m_dark);
    }
    emit themeChanged();
}

void ThemeManager::toggleDark()
{
    setDark(!m_dark);
}

void ThemeManager::rebuild()
{
    m_colors = colorsFor(m_paletteId, m_dark);
}

QString ThemeManager::buildStylesheet() const
{
    const ThemeColors &c = m_colors;
    const QString borderRgba = QStringLiteral("rgba(%1,%2,%3,%4)")
                                   .arg(c.border.red()).arg(c.border.green())
                                   .arg(c.border.blue()).arg(c.border.alpha());
    const QString primarySoftRgba = QStringLiteral("rgba(%1,%2,%3,%4)")
                                        .arg(c.primarySoft.red()).arg(c.primarySoft.green())
                                        .arg(c.primarySoft.blue()).arg(c.primarySoft.alpha());
    const QString clashSoftRgba = QStringLiteral("rgba(%1,%2,%3,%4)")
                                      .arg(c.clashSoft.red()).arg(c.clashSoft.green())
                                      .arg(c.clashSoft.blue()).arg(c.clashSoft.alpha());

    return QStringLiteral(R"(
        * {
            font-family: "Outfit", "Segoe UI", "Noto Sans SC", "Microsoft YaHei UI", "PingFang SC", sans-serif;
        }
        QWidget {
            color: %1;
            background: transparent;
        }
        QMainWindow, QDialog {
            background-color: %2;
        }
        QPushButton:focus { border: 1px solid %6; }
        QScrollArea {
            border: none;
            background: transparent;
        }
        QScrollBar:vertical {
            border: none;
            background: transparent;
            width: 6px;
            margin: 4px 0;
        }
        QScrollBar::handle:vertical {
            background: %3;
            border-radius: 3px;
            min-height: 28px;
        }
        QScrollBar::handle:vertical:hover {
            background: %4;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: none;
            height: 0;
        }
        QLineEdit, QTextEdit {
            background-color: %5;
            border: 1px solid %3;
            border-radius: 10px;
            padding: 8px 12px;
            color: %1;
            font-size: 13px;
            selection-background-color: %6;
            selection-color: %7;
        }
        QLineEdit:focus, QTextEdit:focus {
            border: 1px solid %6;
        }
        QMenu {
            background-color: %8;
            border: 1px solid %3;
            border-radius: 10px;
            padding: 6px;
        }
        QMenu::item {
            padding: 8px 14px;
            border-radius: 8px;
            color: %1;
            font-size: 13px;
        }
        QMenu::item:selected {
            background-color: %9;
            color: %6;
        }
        QToolTip {
            background-color: %1;
            color: %2;
            border: none;
            border-radius: 8px;
            padding: 5px 10px;
            font-size: 12px;
        }
        QPushButton#primaryBtn {
            background-color: %6;
            color: %7;
            border: none;
            border-radius: 10px;
            padding: 9px 18px;
            font-size: 13px;
            font-weight: 700;
        }
        QPushButton#primaryBtn:hover {
            background-color: %10;
        }
        QPushButton#primaryBtn:disabled {
            background-color: %5;
            color: %4;
        }
        QPushButton#clashBtn {
            background-color: %11;
            color: %12;
            border: none;
            border-radius: 10px;
            padding: 8px 15px;
            font-size: 12px;
            font-weight: 700;
        }
        QPushButton#clashBtn:hover {
            background-color: %13;
        }
        QPushButton#secondaryBtn {
            background-color: %16;
            color: %1;
            border: 1px solid %3;
            border-radius: 10px;
            padding: 8px 14px;
            font-size: 13px;
            font-weight: 600;
        }
        QPushButton#secondaryBtn:hover {
            background-color: %5;
        }
        QPushButton#softPrimaryBtn {
            background-color: %9;
            color: %6;
            border: none;
            border-radius: 10px;
            padding: 9px 14px;
            font-size: 13px;
            font-weight: 700;
        }
        QPushButton#softPrimaryBtn:hover {
            background-color: %14;
        }
        QPushButton#ghostBtn {
            background: transparent;
            color: %4;
            border: none;
            border-radius: 10px;
            padding: 6px;
        }
        QPushButton#ghostBtn:hover {
            background-color: %5;
            color: %1;
        }
        QPushButton#clashSoftBtn {
            background-color: %15;
            color: %11;
            border: none;
            border-radius: 12px;
            padding: 6px 12px;
            font-size: 12px;
            font-weight: 700;
        }
    )")
        .arg(c.ink.name(),                    // %1
             c.canvas.name(),                 // %2
             borderRgba,                      // %3
             c.muted.name(),                  // %4
             c.surfaceAlt.name(),             // %5
             c.primary.name(),                // %6
             c.onPrimary.name(),              // %7
             c.surface.name(),                // %8
             primarySoftRgba,                 // %9
             c.primary.lighter(108).name(),   // %10
             c.clash.name(),                  // %11
             c.onClash.name(),                // %12
             c.clash.lighter(108).name(),     // %13
             c.hover.name(),                  // %14
             clashSoftRgba,
             QStringLiteral("rgba(%1,%2,%3,165)").arg(c.surface.red()).arg(c.surface.green()).arg(c.surface.blue()));                  // %15
}

QColor ThemeManager::extractAccentColor(const QImage &image)
{
    if (image.isNull())
        return instance().palette().primary;

    const QImage small = image.scaled(24, 24, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    qint64 r = 0, g = 0, b = 0, count = 0;
    for (int y = 0; y < small.height(); ++y) {
        for (int x = 0; x < small.width(); ++x) {
            const QColor px = small.pixelColor(x, y);
            const int sat = px.hsvSaturation();
            const int val = px.value();
            if (sat < 30 || val < 35 || val > 240)
                continue;
            r += px.red();
            g += px.green();
            b += px.blue();
            ++count;
        }
    }
    if (count == 0)
        return instance().palette().primary;
    return QColor(int(r / count), int(g / count), int(b / count));
}

QColor ThemeManager::paletteAccentForSeed(const QString &seed)
{
    const QByteArray hash = QCryptographicHash::hash(seed.toUtf8(), QCryptographicHash::Md5);
    const quint8 v = static_cast<quint8>(hash.at(0));
    const ThemeColors &c = instance().palette();
    switch (v % 3) {
    case 0: return c.primary;
    case 1: return c.clash;
    default: return c.highlight;
    }
}

QImage ThemeManager::generateFallbackCover(const QString &title, const QString &artist, int size)
{
    QImage img(size, size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    const QByteArray hash = QCryptographicHash::hash((title + artist).toUtf8(), QCryptographicHash::Md5);
    const quint8 h0 = static_cast<quint8>(hash.at(0));
    const quint8 h1 = static_cast<quint8>(hash.at(1));
    const int mode = h0 % 3;

    const ThemeColors &c = instance().palette();
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    p.fillRect(0, 0, size, size, c.surfaceAlt);

    p.save();
    p.translate(size / 2.0, size / 2.0);
    p.rotate(((h1 % 4) * 90));
    p.translate(-size / 2.0, -size / 2.0);

    const qreal s = size;
    if (mode == 0) {
        QPainterPath blob;
        blob.moveTo(0, 0);
        blob.lineTo(s * 0.64, 0);
        blob.quadTo(s * 0.66, s * 0.56, s * 0.24, s * 0.64);
        blob.lineTo(0, s * 0.64);
        blob.closeSubpath();
        p.fillPath(blob, c.primary);

        QPainterPath poly;
        poly.moveTo(s * 0.44, s);
        poly.lineTo(s * 0.68, s * 0.48);
        poly.lineTo(s, s * 0.36);
        poly.lineTo(s, s);
        poly.closeSubpath();
        p.fillPath(poly, c.clash);

        p.setPen(QPen(c.surface, s * 0.045));
        p.setBrush(c.highlight);
        p.drawEllipse(QPointF(s * 0.54, s * 0.52), s * 0.145, s * 0.145);
    } else if (mode == 1) {
        p.setPen(Qt::NoPen);
        p.setBrush(c.clash);
        p.drawRoundedRect(QRectF(-s * 0.06, -s * 0.06, s * 0.62, s * 0.64), s * 0.18, s * 0.18);

        p.setBrush(c.primary);
        p.drawEllipse(QPointF(s * 0.72, s * 0.70), s * 0.34, s * 0.34);

        p.setPen(QPen(c.surface, s * 0.04));
        p.setBrush(c.highlight);
        p.drawRoundedRect(QRectF(s * 0.52, s * 0.14, s * 0.32, s * 0.32), s * 0.08, s * 0.08);
    } else {
        QPainterPath tri;
        tri.moveTo(0, s);
        tri.lineTo(0, s * 0.22);
        tri.lineTo(s * 0.78, s);
        tri.closeSubpath();
        p.fillPath(tri, c.primary);

        p.setPen(Qt::NoPen);
        p.setBrush(c.clash);
        p.drawEllipse(QPointF(s * (0.34 + (h1 % 22) / 100.0), s * 0.46), s * 0.24, s * 0.24);

        p.setBrush(c.highlight);
        p.drawEllipse(QPointF(s * 0.74, s * 0.28), s * 0.13, s * 0.13);
    }
    p.restore();
    return img;
}
