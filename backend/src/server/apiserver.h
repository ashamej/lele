#pragma once

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>

class QNetworkAccessManager;
class LocalLibraryManager;
class PlaylistManager;
class OnlineProvider;
class WebLoginWindow;

struct HttpRequest
{
    QString method;
    QString rawTarget;
    QString path;
    QHash<QString, QString> query;
    QHash<QString, QString> headers;
    QByteArray body;
};

class ApiServer : public QObject
{
    Q_OBJECT

public:
    explicit ApiServer(LocalLibraryManager *library,
                       PlaylistManager *playlists,
                       const QString &staticDir,
                       QObject *parent = nullptr);
    ~ApiServer() override;

    bool start(quint16 port);
    quint16 port() const { return m_port; }

private slots:
    void onNewConnection();

private:
    void onSocketReadyRead(QTcpSocket *socket);
    void onSocketDisconnected(QTcpSocket *socket);
    bool tryParseRequest(QByteArray &buffer, HttpRequest &outReq) const;
    void dispatchRequest(QTcpSocket *socket, const HttpRequest &req);

    // 路由处理
    void handleHealth(QTcpSocket *socket);
    void handleLocalRoutes(QTcpSocket *socket, const HttpRequest &req);
    void handleOnlineRoutes(QTcpSocket *socket, const HttpRequest &req);
    void handlePlaylistRoutes(QTcpSocket *socket, const HttpRequest &req);
    void handleStaticFile(QTcpSocket *socket, const QString &path);

    // 本地音频与封面
    void sendLocalStream(QTcpSocket *socket, const HttpRequest &req, const QString &trackId);
    void sendLocalCover(QTcpSocket *socket, const QString &trackId);
    void sendLocalLyrics(QTcpSocket *socket, const QString &trackId);

    // 在线音源（并发安全：每次请求创建独立临时 Provider）
    OnlineProvider *createProvider(const QString &key, QObject *parent);
    void loadCookies();
    void saveCookies() const;
    void handleOnlineSearch(QTcpSocket *socket, const HttpRequest &req);
    void handleOnlineStreamUrl(QTcpSocket *socket, const HttpRequest &req);
    void handleOnlineLyrics(QTcpSocket *socket, const HttpRequest &req);
    void handleOnlineProxy(QTcpSocket *socket, const HttpRequest &req, bool isImage);
    void startProxyRequest(QPointer<QTcpSocket> socket,
                           const QUrl &url,
                           const QString &providerKey,
                           const QString &rangeHeader,
                           bool isImage,
                           int redirectCount);

    // 响应工具
    static void sendCorsPreflight(QTcpSocket *socket);
    static void sendJson(QTcpSocket *socket, int statusCode, const QJsonObject &obj);
    static void sendError(QTcpSocket *socket, int statusCode, const QString &message);
    static void sendBytes(QTcpSocket *socket,
                          int statusCode,
                          const QByteArray &contentType,
                          const QByteArray &data,
                          const QList<QPair<QByteArray, QByteArray>> &extraHeaders = {});
    static QByteArray reasonPhrase(int statusCode);
    static QByteArray guessAudioMime(const QString &filePath);
    static QByteArray guessStaticMime(const QString &filePath);
    static QString providerReferer(const QString &providerKey);
    static QJsonArray tracksToJson(const QVector<struct Track> &tracks);
    static QJsonObject playlistToJson(const struct Playlist &pl);
    static QJsonArray playlistsToJson(const QVector<struct Playlist> &pls);
    static QJsonArray lyricsToJson(const QVector<struct LyricLine> &lines);

    LocalLibraryManager *m_library = nullptr;
    PlaylistManager *m_playlists = nullptr;
    QString m_staticDir;
    quint16 m_port = 18765;

    QTcpServer *m_server = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QHash<QTcpSocket *, QByteArray> m_buffers;
    QHash<QString, QString> m_cookies;

    // WebLogin 状态
    WebLoginWindow *m_webLogin = nullptr;
    QString m_loginState = QStringLiteral("idle"); // idle | pending | succeeded | failed
    QString m_loginPlatform;
    QString m_loginMessage;
};
