#pragma once

#include <QColor>
#include <QImage>
#include <QObject>
#include <QString>
#include <QVector>

enum class ClashPalette {
    MintPersimmon,    // 薄荷瓷白 × 珊瑚柿红
    UltramarineLime,  // 奶霜米白 × 群青青柠
    SeaSaltApricot    // 海盐冰蓝 × 蜜桃杏橙
};

struct ThemeColors
{
    ClashPalette id = ClashPalette::MintPersimmon;
    QString key;
    QString name;
    QString shortName;
    bool dark = false;

    QColor canvas;
    QColor surface;
    QColor surfaceAlt;
    QColor hover;
    QColor border;
    QColor ink;
    QColor muted;
    QColor primary;
    QColor primarySoft;
    QColor onPrimary;
    QColor clash;
    QColor clashSoft;
    QColor onClash;
    QColor highlight;
    QColor vinyl;

    QColor previewPrimary;
    QColor previewClash;
};

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    static ThemeManager &instance();

    ClashPalette clashPalette() const { return m_paletteId; }
    bool isDark() const { return m_dark; }
    const ThemeColors &palette() const { return m_colors; }

    static QVector<ClashPalette> allPalettes();
    static ThemeColors colorsFor(ClashPalette id, bool dark);

    void loadFromSettings();
    void setPalette(ClashPalette id, bool persist = true);
    void setDark(bool dark, bool persist = true);
    void toggleDark();

    QString buildStylesheet() const;

    // 供 PlaybackController 零改动复用
    static QColor extractAccentColor(const QImage &image);
    static QColor paletteAccentForSeed(const QString &seed);
    static QImage generateFallbackCover(const QString &title, const QString &artist, int size = 320);

signals:
    void themeChanged();

private:
    explicit ThemeManager(QObject *parent = nullptr);
    void rebuild();

    ClashPalette m_paletteId = ClashPalette::MintPersimmon;
    bool m_dark = false;
    ThemeColors m_colors;
};
