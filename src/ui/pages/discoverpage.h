#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class PlaybackController;

class DiscoverPage : public QWidget
{
    Q_OBJECT

public:
    explicit DiscoverPage(PlaybackController *controller, QWidget *parent = nullptr);
    void applyTheme();

signals:
    void openSearchDrawerOnline(const QString &keyword, const QString &providerKey);

private:
    PlaybackController *m_controller = nullptr;
    QWidget *m_banner = nullptr;
    QWidget *m_provGrid = nullptr;
    QWidget *m_hotGrid = nullptr;
};
