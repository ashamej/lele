#pragma once

#include <QList>
#include <QPixmap>
#include <QWidget>

#include "data/metadata/track.h"
#include "services/online/onlinesong.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class QVariantAnimation;
class CoverCache;
class LocalLibraryManager;
class PlaylistManager;
class PlaybackController;

// 双态弹簧滑动开关（本地曲库 <-> 在线搜索）
class DualModeSwitch : public QWidget
{
    Q_OBJECT

public:
    explicit DualModeSwitch(QWidget *parent = nullptr);

    int currentIndex() const { return m_index; }
    void setCurrentIndex(int index, bool animated = true);
    void setLabels(const QString &left, const QString &right);
    void setAccentColors(const QColor &leftColor, const QColor &leftText,
                         const QColor &rightColor, const QColor &rightText);

signals:
    void indexChanged(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QString m_leftLabel = QStringLiteral("本地曲库");
    QString m_rightLabel = QStringLiteral("在线搜索");
    QColor m_leftColor;
    QColor m_leftText;
    QColor m_rightColor;
    QColor m_rightText;
    bool m_useCustomColors = false;
    int m_index = 1;
    qreal m_pos = 1.0;
    QVariantAnimation *m_anim = nullptr;
};

// 带快照横向滑动动画的双面板容器
class SlidingPanelStack : public QWidget
{
    Q_OBJECT

public:
    explicit SlidingPanelStack(QWidget *parent = nullptr);

    void addPanel(QWidget *panel);
    void setCurrentIndex(int index, bool animated = true);
    int currentIndex() const { return m_index; }

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<QWidget *> m_panels;
    int m_index = 0;
    int m_fromIndex = 0;
    int m_toIndex = 0;
    bool m_animating = false;
    qreal m_progress = 1.0;
    QPixmap m_fromSnap;
    QPixmap m_toSnap;
    QVariantAnimation *m_anim = nullptr;
};

// 界面右侧边缘竖向撞色拉手
class DrawerGripButton : public QWidget
{
    Q_OBJECT

public:
    explicit DrawerGripButton(QWidget *parent = nullptr);

    void setState(bool open, bool onlineMode);

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    bool m_open = true;
    bool m_onlineMode = true;
    bool m_hovered = false;
};

// 界面右侧可滑动搜索抽屉（含双态滑块切换本地/在线搜索）
class SearchSlideDrawer : public QWidget
{
    Q_OBJECT

public:
    static constexpr int kGripWidth = 34;
    static constexpr int kPanelWidth = 348;
    static constexpr int kTotalWidth = kGripWidth + kPanelWidth;

    explicit SearchSlideDrawer(LocalLibraryManager *library,
                               PlaylistManager *playlists,
                               PlaybackController *controller,
                               CoverCache *covers,
                               QWidget *parent = nullptr);

    bool isOpen() const { return m_open; }
    bool isOnlineMode() const { return m_modeSwitch->currentIndex() == 1; }
    qreal openProgress() const { return m_openProgress; }
    int visibleWidth() const;

    void setOpen(bool open, bool animated = true);
    void toggleOpen();
    void focusSearch();
    void setModeOnline(bool online, bool animated = true);
    void searchOnlineKeyword(const QString &keyword, const QString &providerKey = QString());
    void setDemoOnlineResults(const QVector<Track> &tracks, const QString &keyword);
    void applyTheme();
    void refreshLocalResults();
    void refreshLoginState();

signals:
    void openProgressChanged(qreal progress);
    void requestImportFolder();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void buildLocalPanel(QWidget *panel);
    void buildOnlinePanel(QWidget *panel);
    void triggerOnlineSearch();
    void rebuildOnlineResults();
    void updateProviderButtons();
    void updateTrackList(QVBoxLayout *layout,
                         const QVector<Track> &tracks,
                         bool isOnlineList,
                         const QString &emptyHint);
    QWidget *createResultRow(const Track &track, const QVector<Track> &context, int idx, bool isOnline);

    LocalLibraryManager *m_library = nullptr;
    PlaylistManager *m_playlists = nullptr;
    PlaybackController *m_controller = nullptr;
    CoverCache *m_covers = nullptr;

    DrawerGripButton *m_grip = nullptr;
    QWidget *m_card = nullptr;
    QLabel *m_titleLabel = nullptr;
    QPushButton *m_closeBtn = nullptr;
    DualModeSwitch *m_modeSwitch = nullptr;
    SlidingPanelStack *m_stack = nullptr;

    // 本地检索控件
    QLineEdit *m_localInput = nullptr;
    QLabel *m_localStatLabel = nullptr;
    QPushButton *m_localImportBtn = nullptr;
    QVBoxLayout *m_localListLayout = nullptr;
    QVector<Track> m_localResults;

    // 在线检索控件
    QString m_activeProvider = QStringLiteral("netease");
    QList<QPushButton *> m_providerBtns;
    QPushButton *m_loginBtn = nullptr;
    QLineEdit *m_onlineInput = nullptr;
    QPushButton *m_onlineSearchBtn = nullptr;
    QLabel *m_onlineStatLabel = nullptr;
    QWidget *m_quickChipsBox = nullptr;
    QVBoxLayout *m_onlineListLayout = nullptr;
    QVector<Track> m_onlineResults;
    bool m_onlineSearched = false;
    bool m_onlineBusy = false;
    QString m_onlineError;

    bool m_open = true;
    qreal m_openProgress = 1.0;
    QVariantAnimation *m_slideAnim = nullptr;
};
