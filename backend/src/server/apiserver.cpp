#include "apiserver.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHostAddress>
#include <QImage>
#include <QJsonDocument>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>
#include <QUrlQuery>
#include <algorithm>
#include <iostream>

#include "core/lyrics/lyricparser.h"
#include "core/playlist/playlistmanager.h"
#include "data/metadata/locallibrarymanager.h"
#include "data/metadata/localmetadatareader.h"
#include "data/metadata/track.h"
#include "services/online/kuwoprovider.h"
#include "services/online/neteaseprovider.h"
#include "services/online/onlineprovider.h"
#include "services/online/qqprovider.h"
#include "ui/dialogs/webloginwindow.h"

namespace {
const char *kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/120.0 Safari/537.36";

constexpr qint64 kStreamChunkBytes = 64 * 1024;
constexpr int kMaxProxyRedirects = 6;

void sendCorsHeaders(QByteArray &out)
{
    out += "Access-Control-Allow-Origin: *\r\n";
    out += "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    out += "Access-Control-Allow-Headers: Content-Type, Range\r\n";
    out += "Access-Control-Expose-Headers: Content-Range, Accept-Ranges, Content-Length\r\n";
}

QByteArray httpReasonPhrase(int statusCode)
{
    switch (statusCode) {
    case 200: return "OK";
    case 201: return "Created";
    case 204: return "No Content";
    case 206: return "Partial Content";
    case 400: return "Bad Request";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 422: return "Unprocessable Entity";
    case 502: return "Bad Gateway";
    default: return "OK";
    }
}

QByteArray buildHeader(int statusCode,
                       const QByteArray &contentType,
                       qint64 contentLength,
                       const QList<QPair<QByteArray, QByteArray>> &extraHeaders)
{
    QByteArray header;
    header += "HTTP/1.1 " + QByteArray::number(statusCode) + " " + httpReasonPhrase(statusCode) + "\r\n";
    if (!contentType.isEmpty())
        header += "Content-Type: " + contentType + "\r\n";
    if (contentLength >= 0)
        header += "Content-Length: " + QByteArray::number(contentLength) + "\r\n";
    sendCorsHeaders(header);
    for (const auto &pair : extraHeaders)
        header += pair.first + ": " + pair.second + "\r\n";
    header += "Connection: close\r\n\r\n";
    return header;
}
} // namespace

ApiServer::ApiServer(LocalLibraryManager *library,
                     PlaylistManager *playlists,
                     const QString &staticDir,
                     QObject *parent)
    : QObject(parent)
    , m_library(library)
    , m_playlists(playlists)
    , m_staticDir(QDir::cleanPath(staticDir))
    , m_server(new QTcpServer(this))
    , m_nam(new QNetworkAccessManager(this))
{
    loadCookies();
    connect(m_server, &QTcpServer::newConnection, this, &ApiServer::onNewConnection);
}

ApiServer::~ApiServer()
{
    if (m_webLogin) {
        m_webLogin->cancel();
        m_webLogin->deleteLater();
        m_webLogin = nullptr;
    }
}

bool ApiServer::start(quint16 port)
{
    if (!m_server->listen(QHostAddress::LocalHost, port)) {
        std::cerr << "Failed to listen on 127.0.0.1:" << port
                  << " - " << m_server->errorString().toStdString() << std::endl;
        return false;
    }
    m_port = m_server->serverPort();
    std::cout << "Lele Pulse backend running at http://127.0.0.1:" << m_port << std::endl;
    std::cout << "Static frontend dir: " << m_staticDir.toStdString() << std::endl;
    std::cout.flush();
    return true;
}

void ApiServer::onNewConnection()
{
    while (QTcpSocket *socket = m_server->nextPendingConnection()) {
        m_buffers.insert(socket, QByteArray());
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { onSocketReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket]() { onSocketDisconnected(socket); });
    }
}

void ApiServer::onSocketReadyRead(QTcpSocket *socket)
{
    if (!m_buffers.contains(socket))
        return;

    QByteArray &buffer = m_buffers[socket];
    buffer.append(socket->readAll());

    HttpRequest req;
    if (!tryParseRequest(buffer, req))
        return;

    m_buffers.remove(socket);
    dispatchRequest(socket, req);
}

void ApiServer::onSocketDisconnected(QTcpSocket *socket)
{
    m_buffers.remove(socket);
    socket->deleteLater();
}

bool ApiServer::tryParseRequest(QByteArray &buffer, HttpRequest &outReq) const
{
    const int headerEnd = buffer.indexOf("\r\n\r\n");
    if (headerEnd < 0)
        return false;

    const QByteArray headerPart = buffer.left(headerEnd);
    const QList<QByteArray> lines = headerPart.split('\n');
    if (lines.isEmpty())
        return false;

    const QByteArray reqLine = lines.first().trimmed();
    const QList<QByteArray> parts = reqLine.split(' ');
    if (parts.size() < 2)
        return false;

    outReq.method = QString::fromLatin1(parts.at(0)).toUpper();
    outReq.rawTarget = QString::fromUtf8(parts.at(1));

    const QUrl targetUrl = QUrl::fromEncoded(parts.at(1));
    outReq.path = targetUrl.path(QUrl::FullyDecoded);
    if (outReq.path.isEmpty())
        outReq.path = QStringLiteral("/");

    const QUrlQuery uq(targetUrl);
    for (const auto &item : uq.queryItems(QUrl::FullyDecoded)) {
        outReq.query.insert(item.first, item.second);
    }

    int contentLength = 0;
    for (int i = 1; i < lines.size(); ++i) {
        const QByteArray line = lines.at(i).trimmed();
        const int colon = line.indexOf(':');
        if (colon <= 0)
            continue;
        const QString key = QString::fromLatin1(line.left(colon).trimmed()).toLower();
        const QString val = QString::fromUtf8(line.mid(colon + 1).trimmed());
        outReq.headers.insert(key, val);
        if (key == QLatin1String("content-length")) {
            contentLength = qMax(0, val.toInt());
        }
    }

    const int bodyStart = headerEnd + 4;
    if (buffer.size() - bodyStart < contentLength)
        return false;

    if (contentLength > 0)
        outReq.body = buffer.mid(bodyStart, contentLength);
    buffer.remove(0, bodyStart + contentLength);
    return true;
}

void ApiServer::dispatchRequest(QTcpSocket *socket, const HttpRequest &req)
{
    if (req.method == QLatin1String("OPTIONS")) {
        sendCorsPreflight(socket);
        return;
    }

    if (req.path == QLatin1String("/api/health")) {
        handleHealth(socket);
        return;
    }
    if (req.path.startsWith(QLatin1String("/api/local/"))) {
        handleLocalRoutes(socket, req);
        return;
    }
    if (req.path.startsWith(QLatin1String("/api/online/"))) {
        handleOnlineRoutes(socket, req);
        return;
    }
    if (req.path.startsWith(QLatin1String("/api/playlists"))
        || req.path == QLatin1String("/api/favorites/toggle")
        || req.path == QLatin1String("/api/recent")) {
        handlePlaylistRoutes(socket, req);
        return;
    }
    if (req.path.startsWith(QLatin1String("/api/"))) {
        sendError(socket, 404, QStringLiteral("API endpoint not found"));
        return;
    }

    handleStaticFile(socket, req.path);
}

void ApiServer::handleHealth(QTcpSocket *socket)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("ok"), true);
    obj.insert(QStringLiteral("name"), QStringLiteral("Lele Music Backend"));
    obj.insert(QStringLiteral("port"), m_port);
    obj.insert(QStringLiteral("staticDirExists"),
               QFileInfo::exists(QDir(m_staticDir).filePath(QStringLiteral("index.html"))));
    obj.insert(QStringLiteral("localTrackCount"), m_library->tracks().size());
    obj.insert(QStringLiteral("playlistCount"), m_playlists->playlists().size());
    sendJson(socket, 200, obj);
}

void ApiServer::handleLocalRoutes(QTcpSocket *socket, const HttpRequest &req)
{
    if (req.path == QLatin1String("/api/local/tracks") && req.method == QLatin1String("GET")) {
        const QString q = req.query.value(QStringLiteral("q")).trimmed();
        const QVector<Track> list = q.isEmpty() ? m_library->tracks() : m_library->search(q);
        QJsonObject obj;
        obj.insert(QStringLiteral("tracks"), tracksToJson(list));
        obj.insert(QStringLiteral("folders"), QJsonArray::fromStringList(m_library->folders()));
        obj.insert(QStringLiteral("totalDurationSec"), m_library->totalDurationSec());
        obj.insert(QStringLiteral("totalCount"), m_library->tracks().size());
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/local/pick-folder") && req.method == QLatin1String("POST")) {
        const QString dir = QFileDialog::getExistingDirectory(
            nullptr, QStringLiteral("选择本地音乐文件夹"), QString(), QFileDialog::ShowDirsOnly);
        QJsonObject obj;
        if (dir.isEmpty()) {
            obj.insert(QStringLiteral("cancelled"), true);
            obj.insert(QStringLiteral("added"), 0);
        } else {
            const int added = m_library->addFolder(dir);
            obj.insert(QStringLiteral("cancelled"), false);
            obj.insert(QStringLiteral("path"), dir);
            obj.insert(QStringLiteral("added"), added);
        }
        obj.insert(QStringLiteral("tracks"), tracksToJson(m_library->tracks()));
        obj.insert(QStringLiteral("folders"), QJsonArray::fromStringList(m_library->folders()));
        obj.insert(QStringLiteral("totalDurationSec"), m_library->totalDurationSec());
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/local/pick-files") && req.method == QLatin1String("POST")) {
        QStringList patterns;
        for (const QString &ext : LocalMetadataReader::supportedAudioExtensions())
            patterns << QStringLiteral("*.") + ext;
        const QString filter = QStringLiteral("音频文件 (%1);;所有文件 (*.*)").arg(patterns.join(QLatin1Char(' ')));
        const QStringList files = QFileDialog::getOpenFileNames(
            nullptr, QStringLiteral("选择本地音乐文件"), QString(), filter);
        QJsonObject obj;
        if (files.isEmpty()) {
            obj.insert(QStringLiteral("cancelled"), true);
            obj.insert(QStringLiteral("added"), 0);
        } else {
            const int added = m_library->addFiles(files);
            obj.insert(QStringLiteral("cancelled"), false);
            obj.insert(QStringLiteral("added"), added);
        }
        obj.insert(QStringLiteral("tracks"), tracksToJson(m_library->tracks()));
        obj.insert(QStringLiteral("folders"), QJsonArray::fromStringList(m_library->folders()));
        obj.insert(QStringLiteral("totalDurationSec"), m_library->totalDurationSec());
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/local/add-folder") && req.method == QLatin1String("POST")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const QString path = body.value(QStringLiteral("path")).toString().trimmed();
        if (path.isEmpty() || !QDir(path).exists()) {
            sendError(socket, 400, QStringLiteral("文件夹路径无效或不存在"));
            return;
        }
        const int added = m_library->addFolder(path);
        QJsonObject obj;
        obj.insert(QStringLiteral("added"), added);
        obj.insert(QStringLiteral("path"), path);
        obj.insert(QStringLiteral("tracks"), tracksToJson(m_library->tracks()));
        obj.insert(QStringLiteral("folders"), QJsonArray::fromStringList(m_library->folders()));
        obj.insert(QStringLiteral("totalDurationSec"), m_library->totalDurationSec());
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/local/rescan") && req.method == QLatin1String("POST")) {
        m_library->rescanAll();
        QJsonObject obj;
        obj.insert(QStringLiteral("tracks"), tracksToJson(m_library->tracks()));
        obj.insert(QStringLiteral("folders"), QJsonArray::fromStringList(m_library->folders()));
        obj.insert(QStringLiteral("totalDurationSec"), m_library->totalDurationSec());
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/local/tracks") && req.method == QLatin1String("DELETE")) {
        const QString id = req.query.value(QStringLiteral("id"));
        if (id.isEmpty()) {
            sendError(socket, 400, QStringLiteral("缺少曲目 id"));
            return;
        }
        m_library->removeTrack(id);
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("tracks"), tracksToJson(m_library->tracks()));
        obj.insert(QStringLiteral("totalDurationSec"), m_library->totalDurationSec());
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/local/folders") && req.method == QLatin1String("DELETE")) {
        const QString path = req.query.value(QStringLiteral("path"));
        if (path.isEmpty()) {
            sendError(socket, 400, QStringLiteral("缺少文件夹路径"));
            return;
        }
        m_library->removeFolder(path);
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("folders"), QJsonArray::fromStringList(m_library->folders()));
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/local/stream") && req.method == QLatin1String("GET")) {
        sendLocalStream(socket, req, req.query.value(QStringLiteral("id")));
        return;
    }
    if (req.path == QLatin1String("/api/local/cover") && req.method == QLatin1String("GET")) {
        sendLocalCover(socket, req.query.value(QStringLiteral("id")));
        return;
    }
    if (req.path == QLatin1String("/api/local/lyrics") && req.method == QLatin1String("GET")) {
        sendLocalLyrics(socket, req.query.value(QStringLiteral("id")));
        return;
    }

    sendError(socket, 404, QStringLiteral("Local endpoint not found"));
}

void ApiServer::sendLocalStream(QTcpSocket *socket, const HttpRequest &req, const QString &trackId)
{
    const Track track = m_library->findById(trackId);
    if (!track.isValid() || !track.isLocal() || track.filePath.isEmpty()) {
        sendError(socket, 404, QStringLiteral("未找到对应的本地曲目"));
        return;
    }

    auto *file = new QFile(track.filePath, socket);
    if (!file->open(QIODevice::ReadOnly)) {
        file->deleteLater();
        sendError(socket, 404, QStringLiteral("无法读取本地音频文件"));
        return;
    }

    const qint64 totalSize = file->size();
    qint64 start = 0;
    qint64 end = totalSize > 0 ? totalSize - 1 : 0;
    bool isRange = false;

    const QString rangeHeader = req.headers.value(QStringLiteral("range"));
    if (rangeHeader.startsWith(QLatin1String("bytes="), Qt::CaseInsensitive) && totalSize > 0) {
        static const QRegularExpression re(QStringLiteral("bytes=(\\d*)-(\\d*)"),
                                           QRegularExpression::CaseInsensitiveOption);
        const QRegularExpressionMatch m = re.match(rangeHeader);
        if (m.hasMatch()) {
            const QString sStr = m.captured(1);
            const QString eStr = m.captured(2);
            if (!sStr.isEmpty())
                start = qBound<qint64>(0, sStr.toLongLong(), totalSize - 1);
            if (!eStr.isEmpty())
                end = qBound<qint64>(start, eStr.toLongLong(), totalSize - 1);
            else
                end = totalSize - 1;
            isRange = true;
        }
    }

    const qint64 length = totalSize > 0 ? (end - start + 1) : 0;
    QList<QPair<QByteArray, QByteArray>> headers{
        {"Accept-Ranges", "bytes"},
        {"Cache-Control", "no-store"},
    };
    if (isRange) {
        headers.emplace_back(QByteArray("Content-Range"),
                             QByteArray("bytes ") + QByteArray::number(start) + "-"
                                 + QByteArray::number(end) + "/" + QByteArray::number(totalSize));
    }

    file->seek(start);
    socket->write(buildHeader(isRange ? 206 : 200, guessAudioMime(track.filePath), length, headers));

    auto *remaining = new qint64(length);
    auto pump = std::make_shared<std::function<void()>>();
    *pump = [socket, file, remaining, pump]() {
        if (socket->state() != QAbstractSocket::ConnectedState) {
            delete remaining;
            file->close();
            return;
        }
        while (*remaining > 0 && socket->bytesToWrite() < 256 * 1024) {
            const qint64 toRead = qMin<qint64>(*remaining, kStreamChunkBytes);
            const QByteArray chunk = file->read(toRead);
            if (chunk.isEmpty()) {
                *remaining = 0;
                break;
            }
            socket->write(chunk);
            *remaining -= chunk.size();
        }
        if (*remaining <= 0) {
            delete remaining;
            file->close();
            socket->disconnectFromHost();
        }
    };

    connect(socket, &QTcpSocket::bytesWritten, socket, [pump](qint64) { (*pump)(); });
    connect(socket, &QTcpSocket::disconnected, socket, [remaining]() {
        // 已断开时 bytesWritten 不会再触发，由对象销毁兜底；此处避免重复释放
        Q_UNUSED(remaining);
    });
    (*pump)();
}

void ApiServer::sendLocalCover(QTcpSocket *socket, const QString &trackId)
{
    const Track track = m_library->findById(trackId);
    if (!track.isValid() || !track.isLocal()) {
        sendError(socket, 404, QStringLiteral("未找到曲目封面"));
        return;
    }

    const QImage cover = LocalMetadataReader::extractCoverImage(track.filePath);
    if (cover.isNull()) {
        sendError(socket, 404, QStringLiteral("该曲目没有内嵌或同目录封面"));
        return;
    }

    QByteArray jpg;
    QBuffer buf(&jpg);
    buf.open(QIODevice::WriteOnly);
    const QImage scaled = (cover.width() > 640 || cover.height() > 640)
                              ? cover.scaled(640, 640, Qt::KeepAspectRatio, Qt::SmoothTransformation)
                              : cover;
    scaled.save(&buf, "JPEG", 88);
    sendBytes(socket, 200, "image/jpeg", jpg, {{"Cache-Control", "public, max-age=86400"}});
}

void ApiServer::sendLocalLyrics(QTcpSocket *socket, const QString &trackId)
{
    const Track track = m_library->findById(trackId);
    if (!track.isValid() || !track.isLocal()) {
        sendError(socket, 404, QStringLiteral("未找到曲目"));
        return;
    }

    const QString lrcPath = LocalMetadataReader::findLocalLyricFile(track.filePath);
    QJsonObject obj;
    if (lrcPath.isEmpty()) {
        obj.insert(QStringLiteral("lines"), QJsonArray());
        obj.insert(QStringLiteral("hint"), QStringLiteral("未找到同名 .lrc 歌词文件"));
        sendJson(socket, 200, obj);
        return;
    }

    const QString text = LocalMetadataReader::loadTextWithAutoEncoding(lrcPath);
    const QVector<LyricLine> lines = parseLrc(text);
    obj.insert(QStringLiteral("lines"), lyricsToJson(lines));
    obj.insert(QStringLiteral("hint"), lines.isEmpty() ? QStringLiteral("歌词文件为空或格式无法识别") : QString());
    sendJson(socket, 200, obj);
}

void ApiServer::loadCookies()
{
    QSettings settings(QStringLiteral("PulseMusic"), QStringLiteral("music_player"));
    m_cookies.clear();
    for (const QString &key : {QStringLiteral("netease"), QStringLiteral("qq"), QStringLiteral("kuwo")}) {
        const QString val = settings.value(QStringLiteral("cookie/") + key).toString().trimmed();
        if (!val.isEmpty())
            m_cookies.insert(key, val);
    }
    // 也检查本应用自身命名空间
    QSettings selfSettings;
    for (const QString &key : {QStringLiteral("netease"), QStringLiteral("qq"), QStringLiteral("kuwo")}) {
        if (!m_cookies.contains(key)) {
            const QString val = selfSettings.value(QStringLiteral("cookie/") + key).toString().trimmed();
            if (!val.isEmpty())
                m_cookies.insert(key, val);
        }
    }
}

void ApiServer::saveCookies() const
{
    QSettings settings;
    for (const QString &key : {QStringLiteral("netease"), QStringLiteral("qq"), QStringLiteral("kuwo")}) {
        const QString val = m_cookies.value(key);
        if (val.isEmpty())
            settings.remove(QStringLiteral("cookie/") + key);
        else
            settings.setValue(QStringLiteral("cookie/") + key, val);
    }
}

OnlineProvider *ApiServer::createProvider(const QString &key, QObject *parent)
{
    OnlineProvider *p = nullptr;
    if (key == QLatin1String("netease"))
        p = new NeteaseProvider(m_nam, parent);
    else if (key == QLatin1String("qq"))
        p = new QqProvider(m_nam, parent);
    else if (key == QLatin1String("kuwo"))
        p = new KuwoProvider(m_nam, parent);
    if (p)
        p->setCookie(m_cookies.value(key));
    return p;
}

void ApiServer::handleOnlineRoutes(QTcpSocket *socket, const HttpRequest &req)
{
    if (req.path == QLatin1String("/api/online/search") && req.method == QLatin1String("GET")) {
        handleOnlineSearch(socket, req);
        return;
    }
    if (req.path == QLatin1String("/api/online/stream-url") && req.method == QLatin1String("GET")) {
        handleOnlineStreamUrl(socket, req);
        return;
    }
    if (req.path == QLatin1String("/api/online/lyrics") && req.method == QLatin1String("GET")) {
        handleOnlineLyrics(socket, req);
        return;
    }
    if (req.path == QLatin1String("/api/online/proxy-audio") && req.method == QLatin1String("GET")) {
        handleOnlineProxy(socket, req, false);
        return;
    }
    if (req.path == QLatin1String("/api/online/proxy-image") && req.method == QLatin1String("GET")) {
        handleOnlineProxy(socket, req, true);
        return;
    }

    if (req.path == QLatin1String("/api/online/auth") && req.method == QLatin1String("GET")) {
        QJsonObject obj;
        obj.insert(QStringLiteral("netease"), !m_cookies.value(QStringLiteral("netease")).isEmpty());
        obj.insert(QStringLiteral("qq"), !m_cookies.value(QStringLiteral("qq")).isEmpty());
        obj.insert(QStringLiteral("kuwo"), true);
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/online/auth/cookie") && req.method == QLatin1String("POST")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const QString providerKey = body.value(QStringLiteral("provider")).toString().trimmed();
        const QString cookie = body.value(QStringLiteral("cookie")).toString().trimmed();
        if (providerKey != QLatin1String("netease") && providerKey != QLatin1String("qq")) {
            sendError(socket, 400, QStringLiteral("不支持的平台"));
            return;
        }
        if (cookie.isEmpty())
            m_cookies.remove(providerKey);
        else
            m_cookies.insert(providerKey, cookie);
        saveCookies();
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("netease"), !m_cookies.value(QStringLiteral("netease")).isEmpty());
        obj.insert(QStringLiteral("qq"), !m_cookies.value(QStringLiteral("qq")).isEmpty());
        obj.insert(QStringLiteral("kuwo"), true);
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/online/auth") && req.method == QLatin1String("DELETE")) {
        const QString providerKey = req.query.value(QStringLiteral("provider")).trimmed();
        m_cookies.remove(providerKey);
        saveCookies();
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("netease"), !m_cookies.value(QStringLiteral("netease")).isEmpty());
        obj.insert(QStringLiteral("qq"), !m_cookies.value(QStringLiteral("qq")).isEmpty());
        obj.insert(QStringLiteral("kuwo"), true);
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/online/auth/web-login") && req.method == QLatin1String("POST")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const QString providerKey = body.value(QStringLiteral("provider")).toString().trimmed();
        if (providerKey != QLatin1String("netease") && providerKey != QLatin1String("qq")) {
            sendError(socket, 400, QStringLiteral("酷我公开接口免登录，仅网易云与 QQ 支持网页登录"));
            return;
        }
        if (m_webLogin) {
            QJsonObject obj;
            obj.insert(QStringLiteral("status"), QStringLiteral("pending"));
            obj.insert(QStringLiteral("platform"), m_loginPlatform);
            obj.insert(QStringLiteral("message"), QStringLiteral("登录窗口已经打开，请在 Edge 浏览器中完成登录"));
            sendJson(socket, 200, obj);
            return;
        }

        m_loginState = QStringLiteral("pending");
        m_loginPlatform = providerKey;
        m_loginMessage = QStringLiteral("正在打开 Edge 网页登录窗口…");
        m_webLogin = new WebLoginWindow(this);
        connect(m_webLogin, &WebLoginWindow::succeeded, this,
                [this](const QString &platform, const QString &cookie) {
                    m_cookies.insert(platform, cookie);
                    saveCookies();
                    m_loginState = QStringLiteral("succeeded");
                    m_loginPlatform = platform;
                    m_loginMessage = QStringLiteral("登录成功，已自动保存凭证");
                    if (m_webLogin) {
                        m_webLogin->deleteLater();
                        m_webLogin = nullptr;
                    }
                });
        connect(m_webLogin, &WebLoginWindow::failed, this,
                [this](const QString &platform, const QString &message) {
                    m_loginState = QStringLiteral("failed");
                    m_loginPlatform = platform;
                    m_loginMessage = message;
                    if (m_webLogin) {
                        m_webLogin->deleteLater();
                        m_webLogin = nullptr;
                    }
                });
        m_webLogin->start(providerKey);

        QJsonObject obj;
        obj.insert(QStringLiteral("status"), m_loginState);
        obj.insert(QStringLiteral("platform"), m_loginPlatform);
        obj.insert(QStringLiteral("message"), m_loginMessage);
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/online/auth/login-status") && req.method == QLatin1String("GET")) {
        QJsonObject obj;
        obj.insert(QStringLiteral("status"), m_loginState);
        obj.insert(QStringLiteral("platform"), m_loginPlatform);
        obj.insert(QStringLiteral("message"), m_loginMessage);
        obj.insert(QStringLiteral("netease"), !m_cookies.value(QStringLiteral("netease")).isEmpty());
        obj.insert(QStringLiteral("qq"), !m_cookies.value(QStringLiteral("qq")).isEmpty());
        obj.insert(QStringLiteral("kuwo"), true);
        sendJson(socket, 200, obj);
        return;
    }

    sendError(socket, 404, QStringLiteral("Online endpoint not found"));
}

void ApiServer::handleOnlineSearch(QTcpSocket *socket, const HttpRequest &req)
{
    const QString providerKey = req.query.value(QStringLiteral("provider"), QStringLiteral("netease")).trimmed();
    const QString keyword = req.query.value(QStringLiteral("q")).trimmed();
    const int limit = qBound(1, req.query.value(QStringLiteral("limit"), QStringLiteral("25")).toInt(), 50);

    if (keyword.isEmpty()) {
        QJsonObject obj;
        obj.insert(QStringLiteral("provider"), providerKey);
        obj.insert(QStringLiteral("tracks"), QJsonArray());
        sendJson(socket, 200, obj);
        return;
    }

    OnlineProvider *p = createProvider(providerKey, this);
    if (!p) {
        sendError(socket, 400, QStringLiteral("不支持的在线平台：") + providerKey);
        return;
    }

    QPointer<QTcpSocket> sockPtr(socket);
    connect(p, &OnlineProvider::searchFinished, this, [p, sockPtr, providerKey](const QList<OnlineSong> &songs) {
        p->deleteLater();
        if (!sockPtr)
            return;
        QJsonArray arr;
        for (const OnlineSong &s : songs)
            arr.append(Track::fromOnlineSong(providerKey, s).toJson());
        QJsonObject obj;
        obj.insert(QStringLiteral("provider"), providerKey);
        obj.insert(QStringLiteral("tracks"), arr);
        sendJson(sockPtr, 200, obj);
    });
    connect(p, &OnlineProvider::searchFailed, this, [p, sockPtr](const QString &msg) {
        p->deleteLater();
        if (!sockPtr)
            return;
        sendError(sockPtr, 502, msg);
    });
    p->search(keyword, limit);
}

void ApiServer::handleOnlineStreamUrl(QTcpSocket *socket, const HttpRequest &req)
{
    const QString providerKey = req.query.value(QStringLiteral("provider")).trimmed();
    const QString songId = req.query.value(QStringLiteral("id")).trimmed();
    if (providerKey.isEmpty() || songId.isEmpty()) {
        sendError(socket, 400, QStringLiteral("缺少 provider 或 id"));
        return;
    }

    OnlineProvider *p = createProvider(providerKey, this);
    if (!p) {
        sendError(socket, 400, QStringLiteral("不支持的在线平台"));
        return;
    }

    OnlineSong song;
    song.id = songId;
    QPointer<QTcpSocket> sockPtr(socket);
    connect(p, &OnlineProvider::streamUrlReady, this, [p, sockPtr, providerKey](const QString &, const QString &url) {
        p->deleteLater();
        if (!sockPtr)
            return;
        QUrl proxy(QStringLiteral("/api/online/proxy-audio"));
        QUrlQuery q;
        q.addQueryItem(QStringLiteral("provider"), providerKey);
        q.addQueryItem(QStringLiteral("url"), url);
        proxy.setQuery(q);

        QJsonObject obj;
        obj.insert(QStringLiteral("url"), url);
        obj.insert(QStringLiteral("proxyUrl"), proxy.toString(QUrl::FullyEncoded));
        sendJson(sockPtr, 200, obj);
    });
    connect(p, &OnlineProvider::streamUrlFailed, this, [p, sockPtr](const QString &, const QString &msg) {
        p->deleteLater();
        if (!sockPtr)
            return;
        sendError(sockPtr, 422, msg);
    });
    p->resolveStreamUrl(song);
}

void ApiServer::handleOnlineLyrics(QTcpSocket *socket, const HttpRequest &req)
{
    const QString providerKey = req.query.value(QStringLiteral("provider")).trimmed();
    const QString songId = req.query.value(QStringLiteral("id")).trimmed();
    if (providerKey.isEmpty() || songId.isEmpty()) {
        sendError(socket, 400, QStringLiteral("缺少 provider 或 id"));
        return;
    }

    OnlineProvider *p = createProvider(providerKey, this);
    if (!p) {
        sendError(socket, 400, QStringLiteral("不支持的在线平台"));
        return;
    }

    OnlineSong song;
    song.id = songId;
    QPointer<QTcpSocket> sockPtr(socket);
    connect(p, &OnlineProvider::lyricsReady, this, [p, sockPtr](const QString &, const QString &lrc) {
        p->deleteLater();
        if (!sockPtr)
            return;
        const QVector<LyricLine> lines = parseLrc(lrc);
        QJsonObject obj;
        obj.insert(QStringLiteral("lines"), lyricsToJson(lines));
        obj.insert(QStringLiteral("hint"), lines.isEmpty() ? QStringLiteral("暂无可显示的同步歌词") : QString());
        sendJson(sockPtr, 200, obj);
    });
    connect(p, &OnlineProvider::lyricsFailed, this, [p, sockPtr](const QString &, const QString &msg) {
        p->deleteLater();
        if (!sockPtr)
            return;
        QJsonObject obj;
        obj.insert(QStringLiteral("lines"), QJsonArray());
        obj.insert(QStringLiteral("hint"), msg);
        sendJson(sockPtr, 200, obj);
    });
    p->fetchLyrics(song);
}

void ApiServer::handleOnlineProxy(QTcpSocket *socket, const HttpRequest &req, bool isImage)
{
    const QString rawUrl = req.query.value(QStringLiteral("url")).trimmed();
    const QString providerKey = req.query.value(QStringLiteral("provider")).trimmed();
    const QUrl targetUrl(rawUrl);
    if (!targetUrl.isValid() || (targetUrl.scheme() != QLatin1String("http") && targetUrl.scheme() != QLatin1String("https"))) {
        sendError(socket, 400, QStringLiteral("无效的代理目标地址"));
        return;
    }

    startProxyRequest(QPointer<QTcpSocket>(socket),
                      targetUrl,
                      providerKey,
                      req.headers.value(QStringLiteral("range")),
                      isImage,
                      0);
}

void ApiServer::startProxyRequest(QPointer<QTcpSocket> socket,
                                  const QUrl &url,
                                  const QString &providerKey,
                                  const QString &rangeHeader,
                                  bool isImage,
                                  int redirectCount)
{
    if (!socket || socket->state() != QAbstractSocket::ConnectedState)
        return;

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kUserAgent));
    request.setRawHeader("Referer", providerReferer(providerKey).toUtf8());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(20000);

    const QString cookie = m_cookies.value(providerKey);
    if (!cookie.isEmpty())
        request.setRawHeader("Cookie", cookie.toUtf8());
    if (!isImage && !rangeHeader.isEmpty())
        request.setRawHeader("Range", rangeHeader.toUtf8());

    QNetworkReply *reply = m_nam->get(request);
    auto headerSent = std::make_shared<bool>(false);
    auto aborted = std::make_shared<bool>(false);

    if (socket) {
        connect(socket, &QTcpSocket::disconnected, reply, [reply, aborted]() {
            *aborted = true;
            reply->abort();
        });
    }

    if (!isImage) {
        connect(reply, &QNetworkReply::readyRead, this, [reply, socket, headerSent, aborted]() {
            if (*aborted || !socket || socket->state() != QAbstractSocket::ConnectedState)
                return;
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (status >= 300 && status < 400)
                return;

            if (!*headerSent) {
                *headerSent = true;
                const int outStatus = status > 0 ? status : 200;
                QByteArray mime = reply->header(QNetworkRequest::ContentTypeHeader).toByteArray();
                if (mime.isEmpty())
                    mime = "audio/mpeg";
                const qint64 len = reply->header(QNetworkRequest::ContentLengthHeader).isValid()
                                       ? reply->header(QNetworkRequest::ContentLengthHeader).toLongLong()
                                       : -1;
                QList<QPair<QByteArray, QByteArray>> headers{{"Accept-Ranges", "bytes"}};
                if (reply->hasRawHeader("Content-Range"))
                    headers.emplace_back(QByteArray("Content-Range"), reply->rawHeader("Content-Range"));
                socket->write(buildHeader(outStatus, mime, len, headers));
            }
            const QByteArray chunk = reply->readAll();
            if (!chunk.isEmpty())
                socket->write(chunk);
        });
    }

    connect(reply, &QNetworkReply::finished, this,
            [this, reply, socket, providerKey, rangeHeader, isImage, redirectCount, headerSent, aborted]() {
                reply->deleteLater();
                if (*aborted || !socket || socket->state() != QAbstractSocket::ConnectedState)
                    return;

                const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const QUrl redirectTarget = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
                if (status >= 300 && status < 400 && redirectTarget.isValid() && redirectCount < kMaxProxyRedirects) {
                    const QUrl nextUrl = reply->url().resolved(redirectTarget);
                    startProxyRequest(socket, nextUrl, providerKey, rangeHeader, isImage, redirectCount + 1);
                    return;
                }

                if (isImage) {
                    if (reply->error() != QNetworkReply::NoError) {
                        sendError(socket, 502, QStringLiteral("封面代理失败"));
                        return;
                    }
                    QByteArray mime = reply->header(QNetworkRequest::ContentTypeHeader).toByteArray();
                    if (mime.isEmpty())
                        mime = "image/jpeg";
                    sendBytes(socket, 200, mime, reply->readAll(), {{"Cache-Control", "public, max-age=86400"}});
                    return;
                }

                if (!*headerSent) {
                    if (reply->error() != QNetworkReply::NoError) {
                        sendError(socket, 502, QStringLiteral("音频流代理失败：") + reply->errorString());
                        return;
                    }
                    QByteArray mime = reply->header(QNetworkRequest::ContentTypeHeader).toByteArray();
                    if (mime.isEmpty())
                        mime = "audio/mpeg";
                    sendBytes(socket, status > 0 ? status : 200, mime, reply->readAll(), {{"Accept-Ranges", "bytes"}});
                    return;
                }

                const QByteArray tail = reply->readAll();
                if (!tail.isEmpty())
                    socket->write(tail);
                socket->disconnectFromHost();
            });
}

void ApiServer::handlePlaylistRoutes(QTcpSocket *socket, const HttpRequest &req)
{
    if (req.path == QLatin1String("/api/playlists") && req.method == QLatin1String("GET")) {
        QJsonObject obj;
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/playlists") && req.method == QLatin1String("POST")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const QString id = m_playlists->createPlaylist(
            body.value(QStringLiteral("name")).toString(),
            body.value(QStringLiteral("description")).toString(),
            body.value(QStringLiteral("accentColorHex")).toString());
        if (id.isEmpty()) {
            sendError(socket, 400, QStringLiteral("歌单名称不能为空"));
            return;
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), id);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 201, obj);
        return;
    }

    if (req.path == QLatin1String("/api/favorites/toggle") && req.method == QLatin1String("POST")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const Track track = Track::fromJson(body.value(QStringLiteral("track")).toObject());
        if (!track.isValid()) {
            sendError(socket, 400, QStringLiteral("曲目信息无效"));
            return;
        }
        const bool favorite = m_playlists->toggleFavorite(track);
        QJsonObject obj;
        obj.insert(QStringLiteral("favorite"), favorite);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    if (req.path == QLatin1String("/api/recent") && req.method == QLatin1String("POST")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const Track track = Track::fromJson(body.value(QStringLiteral("track")).toObject());
        if (track.isValid())
            m_playlists->recordRecentPlay(track);
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    // /api/playlists/:id/...
    const QString prefix = QStringLiteral("/api/playlists/");
    if (!req.path.startsWith(prefix)) {
        sendError(socket, 404, QStringLiteral("Playlist endpoint not found"));
        return;
    }

    const QString rest = req.path.mid(prefix.size());
    const QStringList segs = rest.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    if (segs.isEmpty()) {
        sendError(socket, 400, QStringLiteral("缺少歌单 id"));
        return;
    }

    const QString playlistId = segs.at(0);
    if (segs.size() == 1 && req.method == QLatin1String("PUT")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const bool ok = m_playlists->updatePlaylist(
            playlistId,
            body.value(QStringLiteral("name")).toString(),
            body.value(QStringLiteral("description")).toString(),
            body.value(QStringLiteral("accentColorHex")).toString());
        if (!ok) {
            sendError(socket, 400, QStringLiteral("更新歌单失败（系统歌单不可修改）"));
            return;
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    if (segs.size() == 1 && req.method == QLatin1String("DELETE")) {
        const bool ok = m_playlists->deletePlaylist(playlistId);
        if (!ok) {
            sendError(socket, 400, QStringLiteral("删除歌单失败（系统歌单不可删除）"));
            return;
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    if (segs.size() == 2 && segs.at(1) == QLatin1String("tracks") && req.method == QLatin1String("POST")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        int added = 0;
        if (body.contains(QStringLiteral("tracks"))) {
            QVector<Track> batch;
            for (const QJsonValue &v : body.value(QStringLiteral("tracks")).toArray()) {
                const Track t = Track::fromJson(v.toObject());
                if (t.isValid())
                    batch.append(t);
            }
            added = m_playlists->addTracks(playlistId, batch);
        } else if (body.contains(QStringLiteral("track"))) {
            const Track t = Track::fromJson(body.value(QStringLiteral("track")).toObject());
            if (t.isValid() && m_playlists->addTrack(playlistId, t))
                added = 1;
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("added"), added);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    if (segs.size() == 3 && segs.at(1) == QLatin1String("tracks") && req.method == QLatin1String("DELETE")) {
        bool numOk = false;
        const int idx = segs.at(2).toInt(&numOk);
        if (!numOk || !m_playlists->removeTrackAt(playlistId, idx)) {
            sendError(socket, 400, QStringLiteral("移除歌曲失败"));
            return;
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    if (segs.size() == 2 && segs.at(1) == QLatin1String("reorder") && req.method == QLatin1String("PUT")) {
        const QJsonObject body = QJsonDocument::fromJson(req.body).object();
        const int fromIdx = body.value(QStringLiteral("fromIndex")).toInt(-1);
        const int toIdx = body.value(QStringLiteral("toIndex")).toInt(-1);
        if (!m_playlists->moveTrack(playlistId, fromIdx, toIdx)) {
            sendError(socket, 400, QStringLiteral("排序参数无效"));
            return;
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("ok"), true);
        obj.insert(QStringLiteral("playlists"), playlistsToJson(m_playlists->playlists()));
        sendJson(socket, 200, obj);
        return;
    }

    sendError(socket, 404, QStringLiteral("Playlist action not found"));
}

void ApiServer::handleStaticFile(QTcpSocket *socket, const QString &path)
{
    QString rel = path;
    if (rel.startsWith(QLatin1Char('/')))
        rel.remove(0, 1);
    if (rel.isEmpty())
        rel = QStringLiteral("index.html");

    const QString cleanedRoot = QDir(m_staticDir).canonicalPath();
    if (cleanedRoot.isEmpty()) {
        sendError(socket, 404, QStringLiteral("Frontend build directory not found: ") + m_staticDir);
        return;
    }

    QString fullPath = QDir(cleanedRoot).filePath(rel);
    QFileInfo fi(fullPath);
    if (!fi.exists() || fi.isDir()) {
        fullPath = QDir(cleanedRoot).filePath(QStringLiteral("index.html"));
        fi.setFile(fullPath);
    }

    const QString canonicalFile = fi.canonicalFilePath();
    if (canonicalFile.isEmpty() || !canonicalFile.startsWith(cleanedRoot, Qt::CaseInsensitive)) {
        sendError(socket, 403, QStringLiteral("Forbidden"));
        return;
    }

    QFile file(canonicalFile);
    if (!file.open(QIODevice::ReadOnly)) {
        sendError(socket, 404, QStringLiteral("Not Found"));
        return;
    }
    const QByteArray mime = guessStaticMime(canonicalFile);
    QList<QPair<QByteArray, QByteArray>> headers;
    if (mime.contains("text/html"))
        headers.emplace_back(QByteArray("Cache-Control"), QByteArray("no-cache"));
    else
        headers.emplace_back(QByteArray("Cache-Control"), QByteArray("public, max-age=3600"));

    sendBytes(socket, 200, mime, file.readAll(), headers);
}

void ApiServer::sendCorsPreflight(QTcpSocket *socket)
{
    socket->write(buildHeader(204, QByteArray(), 0, {}));
    socket->disconnectFromHost();
}

void ApiServer::sendJson(QTcpSocket *socket, int statusCode, const QJsonObject &obj)
{
    sendBytes(socket,
              statusCode,
              "application/json; charset=utf-8",
              QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

void ApiServer::sendError(QTcpSocket *socket, int statusCode, const QString &message)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("ok"), false);
    obj.insert(QStringLiteral("error"), message);
    sendJson(socket, statusCode, obj);
}

void ApiServer::sendBytes(QTcpSocket *socket,
                          int statusCode,
                          const QByteArray &contentType,
                          const QByteArray &data,
                          const QList<QPair<QByteArray, QByteArray>> &extraHeaders)
{
    socket->write(buildHeader(statusCode, contentType, data.size(), extraHeaders));
    if (!data.isEmpty())
        socket->write(data);
    socket->disconnectFromHost();
}

QByteArray ApiServer::reasonPhrase(int statusCode)
{
    switch (statusCode) {
    case 200: return "OK";
    case 201: return "Created";
    case 204: return "No Content";
    case 206: return "Partial Content";
    case 400: return "Bad Request";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 422: return "Unprocessable Entity";
    case 502: return "Bad Gateway";
    default: return "OK";
    }
}

QByteArray ApiServer::guessAudioMime(const QString &filePath)
{
    const QString ext = QFileInfo(filePath).suffix().toLower();
    if (ext == QLatin1String("mp3")) return "audio/mpeg";
    if (ext == QLatin1String("flac")) return "audio/flac";
    if (ext == QLatin1String("wav")) return "audio/wav";
    if (ext == QLatin1String("m4a") || ext == QLatin1String("mp4")) return "audio/mp4";
    if (ext == QLatin1String("aac")) return "audio/aac";
    if (ext == QLatin1String("ogg")) return "audio/ogg";
    if (ext == QLatin1String("opus")) return "audio/opus";
    if (ext == QLatin1String("wma")) return "audio/x-ms-wma";
    return "application/octet-stream";
}

QByteArray ApiServer::guessStaticMime(const QString &filePath)
{
    const QString ext = QFileInfo(filePath).suffix().toLower();
    if (ext == QLatin1String("html") || ext == QLatin1String("htm")) return "text/html; charset=utf-8";
    if (ext == QLatin1String("js") || ext == QLatin1String("mjs")) return "application/javascript; charset=utf-8";
    if (ext == QLatin1String("css")) return "text/css; charset=utf-8";
    if (ext == QLatin1String("json")) return "application/json; charset=utf-8";
    if (ext == QLatin1String("svg")) return "image/svg+xml";
    if (ext == QLatin1String("png")) return "image/png";
    if (ext == QLatin1String("jpg") || ext == QLatin1String("jpeg")) return "image/jpeg";
    if (ext == QLatin1String("webp")) return "image/webp";
    if (ext == QLatin1String("ico")) return "image/x-icon";
    if (ext == QLatin1String("woff2")) return "font/woff2";
    if (ext == QLatin1String("woff")) return "font/woff";
    return "application/octet-stream";
}

QString ApiServer::providerReferer(const QString &providerKey)
{
    if (providerKey == QLatin1String("netease"))
        return QStringLiteral("https://music.163.com/");
    if (providerKey == QLatin1String("qq"))
        return QStringLiteral("https://y.qq.com/");
    if (providerKey == QLatin1String("kuwo"))
        return QStringLiteral("https://www.kuwo.cn/");
    return QStringLiteral("http://127.0.0.1/");
}

QJsonArray ApiServer::tracksToJson(const QVector<Track> &tracks)
{
    QJsonArray arr;
    for (const Track &t : tracks)
        arr.append(t.toJson());
    return arr;
}

QJsonObject ApiServer::playlistToJson(const Playlist &pl)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), pl.id);
    obj.insert(QStringLiteral("name"), pl.name);
    obj.insert(QStringLiteral("description"), pl.description);
    obj.insert(QStringLiteral("accentColorHex"), pl.accentColorHex);
    obj.insert(QStringLiteral("isSystem"), pl.isSystem);
    obj.insert(QStringLiteral("createdAt"), pl.createdAt);
    obj.insert(QStringLiteral("totalDurationSec"), pl.totalDurationSec());
    obj.insert(QStringLiteral("tracks"), tracksToJson(pl.tracks));
    return obj;
}

QJsonArray ApiServer::playlistsToJson(const QVector<Playlist> &pls)
{
    QJsonArray arr;
    for (const Playlist &pl : pls)
        arr.append(playlistToJson(pl));
    return arr;
}

QJsonArray ApiServer::lyricsToJson(const QVector<LyricLine> &lines)
{
    QJsonArray arr;
    for (const LyricLine &l : lines) {
        QJsonObject o;
        o.insert(QStringLiteral("timeMs"), l.timeMs);
        o.insert(QStringLiteral("text"), l.text);
        arr.append(o);
    }
    return arr;
}
