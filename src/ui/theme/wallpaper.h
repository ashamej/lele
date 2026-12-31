#pragma once

#include <QImage>
#include <QTimer>
#include <QWidget>

class Wallpaper : public QWidget
{
    Q_OBJECT
public:
    explicit Wallpaper(QWidget *parent);
    void configure();
    void refresh();
    void setAccent(const QColor &color);
    void setPlaying(bool playing);
    static void glass(QWidget *panel, QPainter &p, QRectF area, int radius, int extra = 0);
    static void libraryBanner(QWidget *panel, QPainter &p);
    static QString tint(int extra = 0);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void showEvent(QShowEvent *) override;
    void hideEvent(QHideEvent *) override;
    bool eventFilter(QObject *, QEvent *) override;

private:
    enum Mode { Aurora, Meadow, Album, Photo, Plain, Anime };
    struct Options {
        int mode = Aurora;
        int opacity = 46;
        int blur = 18;
        int brightness = 85;
        int speed = 50;
        bool eco = false;
        bool pause = false;
        QString path;
    } options;
    void schedule();
    void renderFrame();
    bool loadImage(const QString &file);
    bool playbackPaused = false;
    QTimer timer;
    QImage anime, photo, frame, frost;
    QColor accent, target;
    double phase = 0;
};
