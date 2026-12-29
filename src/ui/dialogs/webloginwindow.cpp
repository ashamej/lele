#include "webloginwindow.h"

#include <QAbstractSocket>
#include <QByteArray>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRandomGenerator>
#include <QSet>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>

#ifdef HAVE_QT_WEBSOCKETS
#include <QWebSocket>
#else
// 当本机 Qt 未安装 Qt6WebSockets 组件时，使用极简原生 RFC 6455 本地客户端
// 对接 Edge CDP (ws://127.0.0.1:<port>/devtools/page/...)，完整保留网页登录能力。
class SimpleLocalWebSocket : public QObject
{
    Q_OBJECT

public:
    explicit SimpleLocalWebSocket(QObject *parent = nullptr)
        : QObject(parent)
        , m_socket(new QTcpSocket(this))
    {
        connect(m_socket, &QTcpSocket::connected, this, &SimpleLocalWebSocket::sendHandshake);
        connect(m_socket, &QTcpSocket::readyRead, this, &SimpleLocalWebSocket::onReadyRead);
        connect(m_socket, &QTcpSocket::errorOccurred, this, &SimpleLocalWebSocket::errorOccurred);
        connect(m_socket, &QTcpSocket::disconnected, this, [this]() {
            m_upgraded = false;
        });
    }

    void open(const QUrl &url)
    {
        m_url = url;
        m_upgraded = false;
        m_buffer.clear();
        m_fragBuffer.clear();
        m_fragActive = false;
        const quint16 port = url.port(80) > 0 ? quint16(url.port(80)) : 80;
        m_socket->connectToHost(url.host().isEmpty() ? QStringLiteral("127.0.0.1") : url.host(), port);
    }

    QAbstractSocket::SocketState state() const
    {
        return m_upgraded ? QAbstractSocket::ConnectedState : QAbstractSocket::UnconnectedState;
    }

    void sendTextMessage(const QString &text)
    {
        if (!m_upgraded)
            return;
        sendFrame(0x1, text.toUtf8());
    }

    void close()
    {
        if (m_socket->state() == QAbstractSocket::ConnectedState) {
            if (m_upgraded)
                sendFrame(0x8, QByteArray());
            m_socket->disconnectFromHost();
        }
        m_upgraded = false;
    }

signals:
    void connected();
    void textMessageReceived(const QString &message);
    void errorOccurred(QAbstractSocket::SocketError error);

private:
    void sendHandshake()
    {
        QByteArray keyBytes(16, '\0');
        for (int i = 0; i < 16; ++i)
            keyBytes[i] = char(QRandomGenerator::global()->bounded(256));
        m_secKey = keyBytes.toBase64();

        QString path = m_url.path();
        if (path.isEmpty())
            path = QStringLiteral("/");
        if (m_url.hasQuery())
            path += QLatin1Char('?') + m_url.query(QUrl::FullyEncoded);

        const QString hostHeader = m_url.port() > 0
                                       ? QStringLiteral("%1:%2").arg(m_url.host()).arg(m_url.port())
                                       : m_url.host();

        QByteArray req;
        req += "GET " + path.toUtf8() + " HTTP/1.1\r\n";
        req += "Host: " + hostHeader.toUtf8() + "\r\n";
        req += "Upgrade: websocket\r\n";
        req += "Connection: Upgrade\r\n";
        req += "Sec-WebSocket-Key: " + m_secKey + "\r\n";
        req += "Sec-WebSocket-Version: 13\r\n\r\n";
        m_socket->write(req);
        m_socket->flush();
    }

    void sendFrame(uchar opcode, const QByteArray &payload)
    {
        QByteArray frame;
        frame.append(char(0x80 | (opcode & 0x0F)));

        const quint64 len = quint64(payload.size());
        if (len < 126) {
            frame.append(char(0x80 | uchar(len)));
        } else if (len <= 0xFFFF) {
            frame.append(char(0x80 | 126));
            frame.append(char((len >> 8) & 0xFF));
            frame.append(char(len & 0xFF));
        } else {
            frame.append(char(0x80 | 127));
            for (int shift = 56; shift >= 0; shift -= 8)
                frame.append(char((len >> shift) & 0xFF));
        }

        uchar mask[4];
        for (int i = 0; i < 4; ++i) {
            mask[i] = uchar(QRandomGenerator::global()->bounded(256));
            frame.append(char(mask[i]));
        }

        QByteArray masked;
        masked.resize(payload.size());
        for (int i = 0; i < payload.size(); ++i)
            masked[i] = char(uchar(payload.at(i)) ^ mask[i & 3]);

        frame.append(masked);
        m_socket->write(frame);
        m_socket->flush();
    }

    void onReadyRead()
    {
        m_buffer.append(m_socket->readAll());
        if (!m_upgraded) {
            const int headerEnd = m_buffer.indexOf("\r\n\r\n");
            if (headerEnd < 0)
                return;
            const QByteArray header = m_buffer.left(headerEnd);
            m_buffer.remove(0, headerEnd + 4);

            if (!header.startsWith("HTTP/1.1 101")) {
                emit errorOccurred(QAbstractSocket::ConnectionRefusedError);
                m_socket->abort();
                return;
            }
            const QByteArray expectedAccept =
                QCryptographicHash::hash(m_secKey + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11",
                                         QCryptographicHash::Sha1)
                    .toBase64();
            if (!header.toLower().contains(expectedAccept.toLower())) {
                emit errorOccurred(QAbstractSocket::RemoteHostClosedError);
                m_socket->abort();
                return;
            }
            m_upgraded = true;
            emit connected();
        }

        parseFrames();
    }

    void parseFrames()
    {
        while (m_buffer.size() >= 2) {
            const uchar b0 = uchar(m_buffer.at(0));
            const uchar b1 = uchar(m_buffer.at(1));
            const bool fin = (b0 & 0x80) != 0;
            const uchar opcode = (b0 & 0x0F);
            const bool masked = (b1 & 0x80) != 0;
            quint64 payloadLen = (b1 & 0x7F);
            int offset = 2;

            if (payloadLen == 126) {
                if (m_buffer.size() < 4)
                    return;
                payloadLen = (quint64(uchar(m_buffer.at(2))) << 8)
                           | quint64(uchar(m_buffer.at(3)));
                offset = 4;
            } else if (payloadLen == 127) {
                if (m_buffer.size() < 10)
                    return;
                payloadLen = 0;
                for (int i = 0; i < 8; ++i)
                    payloadLen = (payloadLen << 8) | quint64(uchar(m_buffer.at(2 + i)));
                offset = 10;
            }

            if (masked)
                offset += 4;
            if (quint64(m_buffer.size()) < quint64(offset) + payloadLen)
                return;

            uchar maskKey[4] = {0, 0, 0, 0};
            if (masked) {
                for (int i = 0; i < 4; ++i)
                    maskKey[i] = uchar(m_buffer.at(offset - 4 + i));
            }

            QByteArray payload = m_buffer.mid(offset, int(payloadLen));
            m_buffer.remove(0, offset + int(payloadLen));

            if (masked) {
                for (int i = 0; i < payload.size(); ++i)
                    payload[i] = char(uchar(payload.at(i)) ^ maskKey[i & 3]);
            }

            if (opcode == 0x8) {
                close();
                return;
            }
            if (opcode == 0x9) {
                sendFrame(0xA, payload);
                continue;
            }
            if (opcode == 0xA)
                continue;

            if (opcode == 0x1) {
                if (fin) {
                    emit textMessageReceived(QString::fromUtf8(payload));
                } else {
                    m_fragActive = true;
                    m_fragBuffer = payload;
                }
            } else if (opcode == 0x0 && m_fragActive) {
                m_fragBuffer.append(payload);
                if (fin) {
                    m_fragActive = false;
                    emit textMessageReceived(QString::fromUtf8(m_fragBuffer));
                    m_fragBuffer.clear();
                }
            }
        }
    }

    QTcpSocket *m_socket = nullptr;
    QUrl m_url;
    QByteArray m_secKey;
    QByteArray m_buffer;
    QByteArray m_fragBuffer;
    bool m_upgraded = false;
    bool m_fragActive = false;
};
#endif

WebLoginWindow::WebLoginWindow(QObject *parent)
    : QObject(parent)
{
}

WebLoginWindow::~WebLoginWindow()
{
    m_done = true;
    stopAll();
}

QString WebLoginWindow::edgePath() const
{
    const QStringList candidates{
        QStringLiteral("C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"),
        QStringLiteral("C:/Program Files/Microsoft/Edge/Application/msedge.exe"),
    };
    for (const QString &candidate : candidates) {
        if (QFileInfo::exists(candidate))
            return candidate;
    }
    return QStandardPaths::findExecutable(QStringLiteral("msedge"));
}

void WebLoginWindow::start(const QString &platform)
{
    m_platform = platform;

    if (platform == QLatin1String("netease")) {
        m_loginUrl = QStringLiteral("https://music.163.com/#/login");
        m_domainSuffix = QStringLiteral("163.com");
        m_requiredCookies = QStringList{QStringLiteral("MUSIC_U")};
    } else if (platform == QLatin1String("qq")) {
        m_loginUrl = QStringLiteral("https://y.qq.com/");
        m_domainSuffix = QStringLiteral("qq.com");
        m_requiredCookies = QStringList{QStringLiteral("qqmusic_key"), QStringLiteral("qm_keyst"),
                                        QStringLiteral("qqmusic_session")};
    } else {
        emit failed(platform, QStringLiteral("这个平台不需要网页登录"));
        return;
    }

    const QString edge = edgePath();
    if (edge.isEmpty()) {
        emit failed(platform, QStringLiteral("没找到 Microsoft Edge，无法打开登录网页"));
        return;
    }

    m_nam = new QNetworkAccessManager(this);
    m_profileDir = new QTemporaryDir(QDir(QCoreApplication::applicationDirPath())
                                         .filePath(QStringLiteral("weblogin-XXXXXX")));
    if (!m_profileDir->isValid()) {
        delete m_profileDir;
        m_profileDir = new QTemporaryDir(QDir::tempPath() + QStringLiteral("/music_player-weblogin-XXXXXX"));
    }
    if (!m_profileDir->isValid()) {
        emit failed(platform, QStringLiteral("无法创建临时登录目录"));
        return;
    }

    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost, 0)) {
        emit failed(platform, QStringLiteral("无法分配调试端口"));
        return;
    }
    m_port = probe.serverPort();
    probe.close();

    m_process = new QProcess(this);
    QStringList args;
    args << QStringLiteral("--app=about:blank")
         << QStringLiteral("--user-data-dir=") + QDir::toNativeSeparators(m_profileDir->path())
         << QStringLiteral("--remote-debugging-port=") + QString::number(m_port)
         << QStringLiteral("--remote-allow-origins=*")
         << QStringLiteral("--no-first-run")
         << QStringLiteral("--no-default-browser-check")
         << QStringLiteral("--disable-extensions")
         << QStringLiteral("--disable-sync")
         << QStringLiteral("--no-sandbox")
         << QStringLiteral("--window-size=1000,800");
    m_process->start(edge, args);
    if (!m_process->waitForStarted(5000)) {
        finishFailure(QStringLiteral("无法启动 Edge 登录窗口"));
        return;
    }
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this](int, QProcess::ExitStatus) {
                if (!m_done)
                    finishFailure(QStringLiteral("登录窗口已关闭，未完成登录"));
            });

    m_portTimer = new QTimer(this);
    m_portTimer->setInterval(500);
    connect(m_portTimer, &QTimer::timeout, this, &WebLoginWindow::pollDebugPort);
    m_portTimer->start();
}

void WebLoginWindow::pollDebugPort()
{
    if (m_done)
        return;
    if (++m_portAttempts > 120) {
        finishFailure(QStringLiteral("登录网页没有响应，请重试"));
        return;
    }

    const QUrl url(QStringLiteral("http://127.0.0.1:%1/json").arg(m_port));
    QNetworkReply *reply = m_nam->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (m_done || reply->error() != QNetworkReply::NoError)
            return;
        const QJsonArray targets = QJsonDocument::fromJson(reply->readAll()).array();
        for (const QJsonValue &value : targets) {
            const QJsonObject target = value.toObject();
            const QString ws = target.value(QStringLiteral("webSocketDebuggerUrl")).toString();
            if (!ws.isEmpty() && target.value(QStringLiteral("type")).toString() == QLatin1String("page")) {
                m_portTimer->stop();
                connectToTarget(ws);
                return;
            }
        }
    });
}

void WebLoginWindow::connectToTarget(const QString &wsUrl)
{
    if (m_done || m_ws)
        return;

#ifdef HAVE_QT_WEBSOCKETS
    m_ws = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    connect(m_ws, &QWebSocket::connected, this, [this]() {
#else
    m_ws = new SimpleLocalWebSocket(this);
    connect(m_ws, &SimpleLocalWebSocket::connected, this, [this]() {
#endif
        m_connected = true;
        QJsonObject params;
        params.insert(QStringLiteral("url"), m_loginUrl);
        QJsonObject nav;
        nav.insert(QStringLiteral("id"), ++m_requestId);
        nav.insert(QStringLiteral("method"), QStringLiteral("Page.navigate"));
        nav.insert(QStringLiteral("params"), params);
        m_ws->sendTextMessage(QString::fromUtf8(QJsonDocument(nav).toJson(QJsonDocument::Compact)));

        m_cookieTimer = new QTimer(this);
        m_cookieTimer->setInterval(1500);
        connect(m_cookieTimer, &QTimer::timeout, this, &WebLoginWindow::pollCookies);
        m_cookieTimer->start();
        pollCookies();
    });

#ifdef HAVE_QT_WEBSOCKETS
    connect(m_ws, &QWebSocket::textMessageReceived, this, &WebLoginWindow::handleCdpMessage);
    connect(m_ws, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
#else
    connect(m_ws, &SimpleLocalWebSocket::textMessageReceived, this, &WebLoginWindow::handleCdpMessage);
    connect(m_ws, &SimpleLocalWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
#endif
        if (!m_done && !m_connected)
            finishFailure(QStringLiteral("无法连接登录页调试通道"));
    });
    m_ws->open(QUrl(wsUrl));
}

void WebLoginWindow::pollCookies()
{
    if (m_done || !m_ws || m_ws->state() != QAbstractSocket::ConnectedState)
        return;
    QJsonObject request;
    request.insert(QStringLiteral("id"), ++m_requestId);
    request.insert(QStringLiteral("method"), QStringLiteral("Network.getAllCookies"));
    m_ws->sendTextMessage(QString::fromUtf8(QJsonDocument(request).toJson(QJsonDocument::Compact)));
}

void WebLoginWindow::handleCdpMessage(const QString &message)
{
    if (m_done)
        return;
    const QJsonObject root = QJsonDocument::fromJson(message.toUtf8()).object();
    const QJsonValue resultValue = root.value(QStringLiteral("result"));
    if (!resultValue.isObject())
        return;
    const QJsonArray cookies = resultValue.toObject().value(QStringLiteral("cookies")).toArray();
    if (cookies.isEmpty())
        return;

    QStringList parts;
    QSet<QString> seen;
    bool loggedIn = false;

    for (const QJsonValue &value : cookies) {
        const QJsonObject cookie = value.toObject();
        const QString name = cookie.value(QStringLiteral("name")).toString();
        const QString cookieValue = cookie.value(QStringLiteral("value")).toString();
        const QString domain = cookie.value(QStringLiteral("domain")).toString();
        if (name.isEmpty() || cookieValue.isEmpty() || !domain.contains(m_domainSuffix))
            continue;

        if (m_platform == QLatin1String("netease")
            && name != QLatin1String("MUSIC_U") && name != QLatin1String("__csrf")
            && name != QLatin1String("NMTID") && name != QLatin1String("MUSIC_A")) {
            continue;
        }

        if (m_requiredCookies.contains(name))
            loggedIn = true;
        if (seen.contains(name))
            continue;
        seen.insert(name);
        parts << name + QLatin1Char('=') + cookieValue;
    }

    if (loggedIn && !parts.isEmpty())
        finishSuccess(parts.join(QStringLiteral("; ")));
}

void WebLoginWindow::finishSuccess(const QString &cookie)
{
    if (m_done)
        return;
    m_done = true;
    stopAll();
    emit succeeded(m_platform, cookie);
}

void WebLoginWindow::finishFailure(const QString &message)
{
    if (m_done)
        return;
    m_done = true;
    stopAll();
    emit failed(m_platform, message);
}

void WebLoginWindow::cancel()
{
    finishFailure(QStringLiteral("已取消网页登录"));
}

void WebLoginWindow::stopAll()
{
    if (m_portTimer)
        m_portTimer->stop();
    if (m_cookieTimer)
        m_cookieTimer->stop();
    if (m_ws) {
        m_ws->close();
        m_ws->deleteLater();
        m_ws = nullptr;
    }
    stopBrowser();
}

void WebLoginWindow::stopBrowser()
{
    if (m_process) {
        if (m_process->state() != QProcess::NotRunning) {
            m_process->kill();
            m_process->waitForFinished(2000);
        }
        m_process->deleteLater();
        m_process = nullptr;
    }
    if (m_profileDir) {
        m_profileDir->remove();
        delete m_profileDir;
        m_profileDir = nullptr;
    }
}

#ifndef HAVE_QT_WEBSOCKETS
#include "webloginwindow.moc"
#endif
