#include "qqprovider.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QByteArray>
#include <QRegularExpression>

namespace {
const char *kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/120.0 Safari/537.36";

QNetworkRequest baseRequest(const QUrl &url, const QString &cookie)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kUserAgent));
    request.setRawHeader("Referer", "https://y.qq.com/");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    if (!cookie.isEmpty())
        request.setRawHeader("Cookie", cookie.toUtf8());
    request.setTransferTimeout(12000);
    return request;
}

QNetworkReply *postJson(QNetworkAccessManager *nam, const QUrl &url, const QJsonObject &body, const QString &cookie)
{
    QNetworkRequest request = baseRequest(url, cookie);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    return nam->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
}

// QQ 的歌词有时候是 base64 编码的 LRC，猜一下再解。
QString maybeDecodeLyric(const QString &raw)
{
    if (raw.startsWith(QLatin1Char('[')) || raw.contains(QLatin1Char('\n')))
        return raw;
    static const QRegularExpression base64(QStringLiteral("^[A-Za-z0-9+/=\\r\\n]+$"));
    if (!base64.match(raw).hasMatch())
        return raw;
    const QByteArray decoded = QByteArray::fromBase64(raw.toLatin1());
    if (decoded.contains('[') || decoded.contains('\n'))
        return QString::fromUtf8(decoded);
    return raw;
}
}

void QqProvider::search(const QString &keyword, int limit)
{
    QUrl url(QStringLiteral("https://c.y.qq.com/splcloud/fcgi-bin/smartbox_new.fcg"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("key"), keyword);
    query.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
    query.addQueryItem(QStringLiteral("inCharset"), QStringLiteral("utf-8"));
    query.addQueryItem(QStringLiteral("outCharset"), QStringLiteral("utf-8"));
    url.setQuery(query);

    QNetworkReply *reply = m_nam->get(baseRequest(url, cookie()));
    connect(reply, &QNetworkReply::finished, this, [this, reply, limit]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit searchFailed(QStringLiteral("QQ 音乐搜索失败：") + reply->errorString());
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray items = root.value(QStringLiteral("data")).toObject()
                                     .value(QStringLiteral("song")).toObject()
                                     .value(QStringLiteral("itemlist")).toArray();

        QList<OnlineSong> result;
        for (const QJsonValue &value : items) {
            const QJsonObject item = value.toObject();
            OnlineSong song;
            song.id = item.value(QStringLiteral("mid")).toString();
            song.title = cleanText(item.value(QStringLiteral("name")).toString());
            song.artist = cleanText(item.value(QStringLiteral("singer")).toString());
            const QString albumMid = item.value(QStringLiteral("albummid")).toString().trimmed();
            if (!albumMid.isEmpty()) {
                song.coverUrl = QStringLiteral(
                    "https://y.gtimg.cn/music/photo_new/T002R300x300M000%1.jpg").arg(albumMid);
            }
            if (!song.id.isEmpty() && !song.title.isEmpty())
                result << song;
            if (result.size() >= limit)
                break;
        }
        emit searchFinished(result);
    });
}

void QqProvider::resolveStreamUrl(const OnlineSong &song)
{
    // 取播放地址要经过 vkey 接口。未登录时平台基本都会返回 405，这里如实提示。
    QJsonObject param;
    param.insert(QStringLiteral("guid"), QStringLiteral("10000"));
    param.insert(QStringLiteral("songmid"), QJsonArray{song.id});
    param.insert(QStringLiteral("songtype"), QJsonArray{0});
    param.insert(QStringLiteral("uin"), QStringLiteral("0"));
    param.insert(QStringLiteral("loginflag"), 0);
    param.insert(QStringLiteral("platform"), QStringLiteral("20"));

    QJsonObject req0;
    req0.insert(QStringLiteral("module"), QStringLiteral("vkey.GetVkeyServer"));
    req0.insert(QStringLiteral("method"), QStringLiteral("CgiGetVkey"));
    req0.insert(QStringLiteral("param"), param);

    QJsonObject comm;
    comm.insert(QStringLiteral("uin"), 0);
    comm.insert(QStringLiteral("format"), QStringLiteral("json"));
    comm.insert(QStringLiteral("ct"), 24);
    comm.insert(QStringLiteral("cv"), 0);

    QJsonObject body;
    body.insert(QStringLiteral("req_0"), req0);
    body.insert(QStringLiteral("comm"), comm);

    QNetworkReply *reply = postJson(m_nam, QUrl(QStringLiteral("https://u.y.qq.com/cgi-bin/musicu.fcg")), body, cookie());
    connect(reply, &QNetworkReply::finished, this, [this, reply, song]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit streamUrlFailed(song.id, QStringLiteral("QQ 音乐取播放地址失败"));
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonObject data = root.value(QStringLiteral("req_0")).toObject()
                                     .value(QStringLiteral("data")).toObject();
        const QString purl = data.value(QStringLiteral("midurlinfo")).toArray()
                                 .at(0).toObject()
                                 .value(QStringLiteral("purl")).toString();
        const QString sip = data.value(QStringLiteral("sip")).toArray()
                                .at(0).toString();

        if (purl.isEmpty()) {
            emit streamUrlFailed(song.id, QStringLiteral("QQ 音乐需要登录 Cookie 才能获取播放地址（demo 未接入登录）"));
            return;
        }
        emit streamUrlReady(song.id, sip + purl);
    });
}

void QqProvider::fetchLyrics(const OnlineSong &song)
{
    QJsonObject param;
    param.insert(QStringLiteral("songMID"), song.id);
    param.insert(QStringLiteral("songID"), 0);
    param.insert(QStringLiteral("trans"), 1);
    param.insert(QStringLiteral("roma"), 1);
    param.insert(QStringLiteral("qrc_t"), 0);
    param.insert(QStringLiteral("crypt"), 0);
    param.insert(QStringLiteral("lrc_t"), 0);

    QJsonObject req0;
    req0.insert(QStringLiteral("module"), QStringLiteral("music.musichallSong.PlayLyricInfo"));
    req0.insert(QStringLiteral("method"), QStringLiteral("GetPlayLyricInfo"));
    req0.insert(QStringLiteral("param"), param);

    QJsonObject comm;
    comm.insert(QStringLiteral("ct"), 24);
    comm.insert(QStringLiteral("cv"), 0);
    comm.insert(QStringLiteral("format"), QStringLiteral("json"));
    comm.insert(QStringLiteral("uin"), 0);

    QJsonObject body;
    body.insert(QStringLiteral("req_0"), req0);
    body.insert(QStringLiteral("comm"), comm);

    QNetworkReply *reply = postJson(m_nam, QUrl(QStringLiteral("https://u.y.qq.com/cgi-bin/musicu.fcg")), body, cookie());
    connect(reply, &QNetworkReply::finished, this, [this, reply, song]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit lyricsFailed(song.id, QStringLiteral("歌词请求失败"));
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonObject data = root.value(QStringLiteral("req_0")).toObject()
                                     .value(QStringLiteral("data")).toObject();
        const QString lrc = maybeDecodeLyric(data.value(QStringLiteral("lyric")).toString());
        if (lrc.trimmed().isEmpty()) {
            emit lyricsFailed(song.id, QStringLiteral("暂无歌词（QQ 音乐多数歌词需登录）"));
            return;
        }
        emit lyricsReady(song.id, lrc);
    });
}
