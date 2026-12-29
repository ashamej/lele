#pragma once

#include <QPixmap>
#include <QPoint>
#include <QWidget>

class QVariantAnimation;

// 主题切换「由点到面」零闪烁圆形波纹扩散遮罩层
class RippleTransitionOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit RippleTransitionOverlay(QWidget *parent = nullptr);

    void prepareCover(QWidget *hostWindow,
                      const QPoint &originInHost,
                      const QPixmap &oldSnapshot);
    void beginReveal(int durationMs = 520);

    void setProgressForVerify(QWidget *hostWindow,
                              const QPixmap &oldSnapshot,
                              const QPoint &originInHost,
                              qreal progress);
    void clearOverlay();

signals:
    void finished();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    qreal computeMaxRadius(const QSize &size, const QPoint &origin) const;

    QVariantAnimation *m_anim = nullptr;
    QPixmap m_oldSnapshot;
    QPoint m_origin;
    qreal m_maxRadius = 0.0;
    qreal m_progress = 0.0;
    bool m_active = false;
};
