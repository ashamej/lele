#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class QVBoxLayout;
class PlaylistManager;
class LocalLibraryManager;

class SidebarWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SidebarWidget(LocalLibraryManager *library,
                           PlaylistManager *playlists,
                           QWidget *parent = nullptr);

    void setActiveRoute(const QString &route); // "library" | "discover" | "playlist:<id>"
    void setCompact(bool compact);
    void applyTheme();
    void refreshPlaylists();

signals:
    void routeSelected(const QString &route);
    void newPlaylistRequested();
    void importFolderRequested();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPushButton *makeNavBtn(const QString &route,
                            const QString &label,
                            const QString &countText,
                            const QColor &dotColor,
                            bool isHeart = false,
                            bool isLibrary = false,
                            bool isDiscover = false,
                            bool isClock = false);

    LocalLibraryManager *m_library = nullptr;
    PlaylistManager *m_playlists = nullptr;
    QString m_activeRoute = QStringLiteral("library");

    bool m_compact = false;
    QWidget *m_brandLogo = nullptr;
    QLabel *m_brandTitle = nullptr;
    QLabel *m_brandSub = nullptr;
    QVBoxLayout *m_sysNavLayout = nullptr;
    QVBoxLayout *m_userNavLayout = nullptr;
    QLabel *m_userHeader = nullptr;
    QLabel *m_userCount = nullptr;
    QPushButton *m_newPlBtn = nullptr;
    QPushButton *m_importBtn = nullptr;
};
