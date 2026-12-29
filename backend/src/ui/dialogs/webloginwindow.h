#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

class QProcess;
class QNetworkAccessManager;
class QTimer;
#ifdef HAVE_QT_WEBSOCKETS
class QWebSocket;
#else
class SimpleLocalWebSocket;
#endif

// 用系统自带的 Microsoft Edge 打开平台官网登录页，再通过 Chrome DevTools 协议
// 读回登录后的 Cookie。思路来自 yorushika-player 的 Electron 登录窗口
// （隔离会话打开官网 → 轮询 Cookie → 拿到 MUSIC_U 就保存关窗）。
class WebLoginWindow : public QObject
{
    Q_OBJECT

public:
    explicit WebLoginWindow(QObject *parent = nullptr);
    ~WebLoginWindow() override;

    void start(const QString &platform);
    void cancel();

signals:
    void succeeded(const QString &platform, const QString &cookie);
    void failed(const QString &platform, const QString &message);

private:
    void pollDebugPort();
    void connectToTarget(const QString &wsUrl);
    void pollCookies();
    void handleCdpMessage(const QString &message);
    void finishSuccess(const QString &cookie);
    void finishFailure(const QString &message);
    void stopAll();
    void stopBrowser();
    QString edgePath() const;

    QString m_platform;
    QString m_loginUrl;
    QString m_domainSuffix;
    QStringList m_requiredCookies;

    QProcess *m_process = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
#ifdef HAVE_QT_WEBSOCKETS
    QWebSocket *m_ws = nullptr;
#else
    SimpleLocalWebSocket *m_ws = nullptr;
#endif
    QTimer *m_portTimer = nullptr;
    QTimer *m_cookieTimer = nullptr;
    QTemporaryDir *m_profileDir = nullptr;

    int m_port = 0;
    int m_requestId = 0;
    int m_portAttempts = 0;
    bool m_done = false;
    bool m_connected = false;
};
