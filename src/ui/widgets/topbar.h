#pragma once

#include <QPoint>
#include <QWidget>

#include "ui/theme/thememanager.h"

class QLabel;
class QPushButton;

// 双色斜切撞色圆点按钮
class PaletteDotButton : public QWidget
{
    Q_OBJECT

public:
    explicit PaletteDotButton(ClashPalette id, QWidget *parent = nullptr);
    ClashPalette paletteId() const { return m_id; }

signals:
    void selected(ClashPalette id, const QPoint &globalCenter);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    ClashPalette m_id;
    bool m_hovered = false;
};

class TopBarWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TopBarWidget(QWidget *parent = nullptr);

    void setHistoryEnabled(bool back, bool forward);
    void setShowViewToggle(bool show);
    void setGridMode(bool grid);
    void setDrawerOpen(bool open);
    void applyTheme();

signals:
    void appearanceRequested();
    void backRequested();
    void forwardRequested();
    void viewModeChanged(bool grid);
    void paletteSwitchRequested(ClashPalette id, const QPoint &globalOrigin);
    void darkToggleRequested(const QPoint &globalOrigin);
    void drawerToggleRequested();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPushButton *m_back = nullptr;
    QPushButton *m_forward = nullptr;
    QLabel *m_searchHint = nullptr;
    QWidget *m_viewBox = nullptr;
    QPushButton *m_listBtn = nullptr;
    QPushButton *m_gridBtn = nullptr;
    QWidget *m_dotsBox = nullptr;
    QPushButton *m_wallpaper = nullptr;
    QPushButton *m_darkBtn = nullptr;
    QPushButton *m_drawerBtn = nullptr;
    bool m_gridMode = false;
    bool m_drawerOpen = false;
};
