#include "wallpaper.h"
#include "thememanager.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QImageReader>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <cmath>

namespace {
QColor mix(QColor a, QColor b, double t)
{
    return QColor::fromRgbF(a.redF() + (b.redF()-a.redF())*t,
                            a.greenF() + (b.greenF()-a.greenF())*t,
                            a.blueF() + (b.blueF()-a.blueF())*t);
}
QColor layer(int opacity)
{
    QColor c = ThemeManager::instance().palette().surface;
    c.setAlphaF(qBound(0, opacity, 100) / 100.0);
    return c;
}
}

Wallpaper::Wallpaper(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    timer.setTimerType(Qt::PreciseTimer);
    parent->installEventFilter(this);
    QSettings s;
    s.beginGroup("glass");
    // Import the local preset once. Keep personal artwork outside the source tree.
    const QString bundled = QCoreApplication::applicationDirPath() + "/wallpapers/anime.jpg";
    QDir profile(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    const QString local = profile.filePath("wallpapers/anime.jpg");
    if (QFile::exists(bundled) && !QFile::exists(local) && profile.mkpath("wallpapers"))
        QFile::copy(bundled, local);
    if (!anime.load(local)) anime.load(bundled);
    options.mode = qBound(0, s.value("mode", Aurora).toInt(), int(Anime));
    if (!anime.isNull() && !s.value("animeImported", false).toBool()) {
        options.mode = Anime;
        s.setValue("mode", int(Anime));
        s.setValue("animeImported", true);
    }
    if (options.mode == Anime && anime.isNull()) options.mode = Aurora;
    options.opacity = qBound(30, s.value("opacity", 46).toInt(), 100);
    options.blur = qBound(0, s.value("blur", 18).toInt(), 48);
    options.brightness = qBound(30, s.value("brightness", 85).toInt(), 100);
    options.speed = qBound(0, s.value("speed", 50).toInt(), 100);
    options.eco = s.value("eco", false).toBool();
    options.pause = s.value("pause", false).toBool();
    options.path = s.value("path").toString();
    if (options.mode == Photo && !loadImage(options.path)) options.mode = Aurora;
    connect(&timer, &QTimer::timeout, this, [this]() {
        phase += timer.interval() * options.speed * 0.000005;
        if (target.isValid() && accent != target)
            accent = mix(accent, target, options.eco ? .18 : .09);
        renderFrame();
    });
}

void Wallpaper::setPlaying(bool playing)
{
    playbackPaused = !playing;
    schedule();
}

void Wallpaper::setAccent(const QColor &color)
{
    target = color.isValid() ? color : ThemeManager::instance().palette().primary;
    if (!accent.isValid() || !timer.isActive()) accent = target;
    if (options.mode == Album) renderFrame();
}

void Wallpaper::schedule()
{
    if (options.mode >= Photo || options.speed == 0 || (options.pause && playbackPaused) ||
        !isVisible() || window()->isMinimized()) {
        timer.stop();
        return;
    }
    const int interval = options.eco ? 83 : 41;
    if (!timer.isActive() || timer.interval() != interval)
        timer.start(interval);
}

bool Wallpaper::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange) schedule();
    return QWidget::eventFilter(obj, event);
}

void Wallpaper::showEvent(QShowEvent *) { schedule(); }
void Wallpaper::hideEvent(QHideEvent *) { timer.stop(); }
void Wallpaper::resizeEvent(QResizeEvent *) { renderFrame(); }
void Wallpaper::refresh() { renderFrame(); schedule(); }

bool Wallpaper::loadImage(const QString &file)
{
    if (file.isEmpty()) return false;
    QImageReader reader(file);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (size.width() > 2560 || size.height() > 2560)
        reader.setScaledSize(size.scaled(2560, 2560, Qt::KeepAspectRatio));
    const QImage img = reader.read();
    if (img.isNull()) return false;
    photo = img;
    options.path = file;
    return true;
}

void Wallpaper::renderFrame()
{
    if (size().isEmpty()) return;
    const auto &c = ThemeManager::instance().palette();
    const bool picture = options.mode == Photo || options.mode == Anime;
    const int w = picture ? qMin(width(), 1920) : (options.eco ? 256 : 448);
    const int h = qMax(1, w*height()/width());
    frame = QImage(w, h, QImage::Format_RGB32);
    frame.fill(c.canvas);
    QPainter p(&frame);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QImage &image = options.mode == Anime ? anime : photo;
    if (picture && !image.isNull()) {
        QRect dest(QPoint(), image.size().scaled(w, h, Qt::KeepAspectRatioByExpanding));
        dest.moveCenter(frame.rect().center());
        p.drawImage(dest, image);
    } else if (options.mode < Photo) {
        // Native four-colour field inspired by TWallpaper. Meadow uses its example palette.
        QColor a("#32cab7"), b("#4977cf"), d("#ffa68a"), e("#fbe692");
        if (c.id == ClashPalette::UltramarineLime) {
            a = QColor("#8795ff"); b = QColor("#2b4cab"); d = QColor("#b7eb8c"); e = QColor("#ffe6ab");
        } else if (c.id == ClashPalette::SeaSaltApricot) {
            a = QColor("#77dbfa"); b = QColor("#546dc6"); d = QColor("#ff9275"); e = QColor("#ffdbb2");
        }
        if (options.mode == Meadow) {
            a = QColor("#6ba587"); b = QColor("#88b884"); d = QColor("#d5d88d"); e = QColor("#dbddbb");
        } else if (options.mode == Album && accent.isValid()) {
            a = accent;
            b = mix(accent, c.primary, .55);
            d = mix(accent, c.clash, .72);
            e = mix(accent, c.surface, .6);
        }
        if (c.dark && options.mode == Aurora) {
            b = QColor("#08134e");
            e = c.id == ClashPalette::MintPersimmon ? QColor("#66ffe3") : QColor("#58dfff");
            d = c.id == ClashPalette::SeaSaltApricot ? QColor("#ff8864") : QColor("#873ee5");
            a = c.id == ClashPalette::UltramarineLime ? QColor("#4758fa") : QColor("#008a97");
        }
        p.scale(w, h);
        QLinearGradient sky(0, 0, 1, .7);
        sky.setColorAt(0, b); sky.setColorAt(.45, a); sky.setColorAt(1, d);
        p.fillRect(QRectF(0, 0, 1, 1), sky);
        auto glow = [&](double x, double y, QColor color, double radius) {
            QRadialGradient g(x, y, radius);
            g.setColorAt(0, color);
            color.setAlpha(0);
            g.setColorAt(1, color);
            p.fillRect(QRectF(0, 0, 1, 1), g);
        };
        glow(.63+.34*std::cos(phase), .2+.27*std::sin(phase), e, .55);
        glow(.78+.23*std::sin(phase), .77+.24*std::cos(phase*.8), b, .6);
        glow(.2+.13*std::cos(phase), .6+.25*std::sin(phase*.7), a, .5);
        // Broad, translucent ribbons with a narrow light-catching edge.
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 3; ++i) {
            double y = .38 + i*.25 + .16*std::sin(phase+i);
            QPainterPath wave;
            wave.moveTo(0, y);
            wave.cubicTo(.35, y+.65*std::cos(phase*.7+i), .59, y-.7, 1, y-.2+.17*std::sin(phase+i));
            wave.lineTo(1, 1); wave.lineTo(0, 1); wave.closeSubpath();
            QLinearGradient sheen(0, y, 1, y-.2);
            sheen.setColorAt(0, QColor(255,255,255,12));
            sheen.setColorAt(.47, QColor(255,255,255,c.dark ? 55 : 104));
            sheen.setColorAt(1, QColor(255,255,255,24));
            p.fillPath(wave, sheen);
        }
        p.resetTransform();
        // Fine light flecks drift with the field, independent of playback timing.
        p.setPen(Qt::NoPen);
        for (int n = 1; n <= 86; ++n) {
            const double x = std::fmod(n*.618034 + .018*std::sin(phase+n) + 1., 1.);
            const double y = std::fmod(n*.414214 + .032*std::cos(phase+n*.3) + 1., 1.);
            const double radius = .32 + (n%5)*.14;
            p.setBrush(QColor(255,255,255, int(110 + 70*std::sin(phase*3+n))));
            p.drawEllipse(QPointF(x*w, y*h), radius, radius);
        }
    }
    if (options.mode != Plain) {
        p.fillRect(frame.rect(), QColor(0,0,0, (100-options.brightness)*1.4));
        QColor veil = c.canvas;
        veil.setAlpha(options.mode == Anime ? (c.dark ? 96 : 20) : c.dark ? (options.mode == Aurora ? 85 : 148) : 48);
        p.fillRect(frame.rect(), veil);
    }
    p.end();
    // One downsampled texture for all panels, aligned in window coordinates.
    const int blur = options.mode == Anime ? options.blur / 4 : options.blur;
    frost = blur == 0 ? frame : frame.scaled(qMax(8,width()/blur),
        qMax(8,height()/blur), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    update();
}

void Wallpaper::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(rect(), frame);
}

QString Wallpaper::tint(int extra)
{
    const QColor col = layer(60 + extra);
    return QStringLiteral("rgba(%1,%2,%3,%4)").arg(col.red()).arg(col.green()).arg(col.blue()).arg(col.alpha());
}

void Wallpaper::glass(QWidget *panel, QPainter &p, QRectF area, int radius, int extra)
{
    auto *bg = panel->window()->findChild<Wallpaper *>(QString(), Qt::FindDirectChildrenOnly);
    const auto &c = ThemeManager::instance().palette();
    QPainterPath path;
    path.addRoundedRect(area, radius, radius);
    if (!bg || bg->options.mode == Plain) {
        p.fillPath(path, c.surface);
        return;
    }
    p.save();
    p.setClipPath(path, Qt::IntersectClip);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QPoint origin = panel->mapTo(panel->window(), QPoint()) - bg->pos();
    p.drawImage(QRect(-origin, bg->size()), bg->frost);
    const int legibility = bg->options.mode == Anime ? 13 : 0;
    p.fillPath(path, layer(bg->options.opacity + extra + (c.dark ? 9 : 0) + legibility));
    p.restore();
    if (radius > 0) {
        p.save();
        p.setPen(QPen(QColor(255,255,255,c.dark ? 65 : 155), 1));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        p.restore();
    }
}

void Wallpaper::libraryBanner(QWidget *panel, QPainter &p)
{
    const QRectF area = QRectF(panel->rect()).adjusted(1, 1, -1, -1);
    auto *bg = panel->window()->findChild<Wallpaper *>(QString(), Qt::FindDirectChildrenOnly);
    if (!bg || bg->options.mode != Anime) {
        glass(panel, p, area, 24, -6);
        return;
    }
    const auto &c = ThemeManager::instance().palette();
    QPainterPath clip;
    clip.addRoundedRect(area, 24, 24);
    p.save();
    p.setClipPath(clip);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const qreal width = area.width();
    const qreal height = area.height();
    const qreal span = qMin(width, qMax(height * 3.3, width * .64));
    // Keep the face in the free space to the right of the library controls.
    const qreal center = qMax(width * .77, qMin(width - 105, 730.0));
    const qreal scale = qMax(span, 2 * (width + 2 - center));
    p.fillRect(area, c.surface);
    const qreal imageHeight = scale * bg->anime.height() / bg->anime.width();
    const qreal top = qMin(-height * .045, height * .45 - imageHeight * .26);
    p.drawImage(QRectF(center - scale / 2, top, scale, imageHeight), bg->anime);
    QLinearGradient shade(center - scale / 2, 0, center - 36, 0);
    QColor base = c.surface;
    shade.setColorAt(0, base);
    base.setAlpha(225);
    shade.setColorAt(.44, base);
    base.setAlpha(0);
    shade.setColorAt(1, base);
    p.fillRect(area, shade);
    p.fillRect(area, QColor(0, 0, 0, 100 - bg->options.brightness));
    p.restore();
}

void Wallpaper::configure()
{
    const Options before = options;
    const QImage previousImage = photo;
    QDialog dlg(window());
    dlg.setObjectName("appearanceDialog");
    dlg.setAttribute(Qt::WA_DontShowOnScreen, window()->testAttribute(Qt::WA_DontShowOnScreen));
    dlg.setWindowTitle(QStringLiteral("外观与壁纸"));
    dlg.setMinimumWidth(390);
    auto *form = new QFormLayout(&dlg);
    form->setContentsMargins(24, 24, 24, 22);
    form->setSpacing(16);
    const auto &colors = ThemeManager::instance().palette();
    dlg.setStyleSheet(QStringLiteral(
        "QDialog { background: %1; } QLabel, QCheckBox { font-size: 13px; } "
        "QSlider::groove:horizontal { height: 5px; border-radius: 2px; background: %2; } "
        "QSlider::sub-page:horizontal { background: %3; border-radius: 2px; } "
        "QSlider::handle:horizontal { width: 14px; margin: -5px 0; background: %3; border-radius: 7px; } "
        "QSlider::handle:horizontal:disabled, QSlider::sub-page:horizontal:disabled { background: %2; }")
        .arg(colors.surface.name(), colors.surfaceAlt.name(), colors.primary.name()));
    auto *mode = new QComboBox(&dlg);
    mode->addItems({"流光 · 跟随主题", "草甸 · TWallpaper", "专辑取色", "本地图片", "纯色"});
    if (!anime.isNull()) {
        mode->setIconSize(QSize(64, 36));
        mode->addItem(QIcon(QPixmap::fromImage(anime.scaled(128, 72, Qt::KeepAspectRatio,
                                                           Qt::SmoothTransformation))), "二次元风");
    }
    mode->setCurrentIndex(options.mode);
    mode->setStyleSheet(QStringLiteral("QComboBox, QAbstractItemView { background: %1; color: %2; padding: 6px; }")
        .arg(ThemeManager::instance().palette().surface.name(), ThemeManager::instance().palette().ink.name()));
    form->addRow("壁纸", mode);
    auto *pick = new QPushButton("选择本地图片…", &dlg);
    pick->setObjectName("secondaryBtn");
    form->addRow("", pick);
    auto slider = [&](QString title, int &value, int min, int max, QString suffix) {
        auto *row = new QHBoxLayout();
        auto *bar = new QSlider(Qt::Horizontal, &dlg);
        bar->setAccessibleName(title);
        bar->setRange(min, max);
        bar->setValue(value);
        auto *number = new QLabel(QString::number(value) + suffix, &dlg);
        number->setFixedWidth(52);
        row->addWidget(bar, 1);
        row->addWidget(number);
        form->addRow(title, row);
        connect(bar, &QSlider::valueChanged, &dlg, [this, &value, number, suffix](int v) {
            value = v;
            number->setText(QString::number(v) + suffix);
            refresh();
        });
        return bar;
    };
    auto *opacity = slider("面板不透明度", options.opacity, 30, 100, "%");
    auto *blur = slider("背景模糊", options.blur, 0, 48, " px");
    auto *brightness = slider("壁纸亮度", options.brightness, 30, 100, "%");
    auto *speed = slider("流动速度", options.speed, 0, 100, "%");
    speed->setObjectName("motionSpeed");
    auto *eco = new QCheckBox("节能模式（约 12 帧/秒）", &dlg);
    auto *pause = new QCheckBox("播放暂停时停止流动", &dlg);
    eco->setObjectName("economy");
    eco->setChecked(options.eco);
    pause->setChecked(options.pause);
    form->addRow(eco);
    form->addRow(pause);
    auto sync = [&]() {
        opacity->setEnabled(options.mode != Plain);
        blur->setEnabled(options.mode != Plain);
        brightness->setEnabled(options.mode != Plain);
        speed->setEnabled(options.mode < Photo);
        eco->setEnabled(options.mode < Photo);
        pause->setEnabled(options.mode < Photo);
        refresh();
    };
    auto choosePhoto = [&]() {
        const QString file = QFileDialog::getOpenFileName(&dlg, "选择壁纸", {}, "图片 (*.png *.jpg *.jpeg *.webp *.bmp)");
        if (file.isEmpty()) return false;
        if (loadImage(file)) return true;
        QMessageBox::warning(&dlg, "无法加载", "请换一张可读取的本地图片。");
        return false;
    };
    connect(mode, &QComboBox::currentIndexChanged, &dlg, [&](int index) {
        if (index == Photo && photo.isNull() && !loadImage(options.path) && !choosePhoto()) {
            mode->setCurrentIndex(options.mode);
            return;
        }
        options.mode = index;
        sync();
    });
    connect(pick, &QPushButton::clicked, &dlg, [&]() {
        if (choosePhoto()) { mode->setCurrentIndex(Photo); sync(); }
    });
    connect(eco, &QCheckBox::toggled, &dlg, [&](bool enabled) { options.eco = enabled; refresh(); });
    connect(pause, &QCheckBox::toggled, &dlg, [&](bool enabled) { options.pause = enabled; schedule(); });
    auto *buttons = new QDialogButtonBox(&dlg);
    auto *save = buttons->addButton("保存", QDialogButtonBox::AcceptRole);
    save->setObjectName("primaryBtn");
    buttons->addButton("取消", QDialogButtonBox::RejectRole)->setObjectName("secondaryBtn");
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    auto *reset = buttons->addButton("恢复默认", QDialogButtonBox::ResetRole);
    reset->setObjectName("secondaryBtn");
    connect(reset, &QPushButton::clicked, &dlg, [&]() {
        const Options defaults;
        mode->setCurrentIndex(defaults.mode);
        opacity->setValue(defaults.opacity);
        blur->setValue(defaults.blur);
        brightness->setValue(defaults.brightness);
        speed->setValue(defaults.speed);
        eco->setChecked(defaults.eco);
        pause->setChecked(defaults.pause);
    });
    for (auto *button : buttons->buttons()) {
        button->setMinimumHeight(36);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; border-radius: 9px; padding: 0 16px; color: %2; } "
            "QPushButton:hover, QPushButton:focus { border: 1px solid %3; }")
            .arg(button == save ? colors.primary.name() : colors.surfaceAlt.name(),
                 button == save ? colors.onPrimary.name() : colors.ink.name(), colors.primary.name()));
    }
    form->addRow(buttons);
    sync();
    if (dlg.exec() != QDialog::Accepted) {
        options = before;
        photo = previousImage;
        refresh();
        return;
    }
    QSettings s;
    s.beginGroup("glass");
    s.setValue("mode", options.mode);
    s.setValue("opacity", options.opacity);
    s.setValue("blur", options.blur);
    s.setValue("brightness", options.brightness);
    s.setValue("speed", options.speed);
    s.setValue("eco", options.eco);
    s.setValue("pause", options.pause);
    s.setValue("path", options.path);
}
