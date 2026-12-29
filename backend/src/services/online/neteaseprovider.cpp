#include "neteaseprovider.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

namespace {
const char *kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/120.0 Safari/537.36";

QNetworkRequest makeRequest(const QUrl &url, const QString &cookie)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kUserAgent));
    request.setRawHeader("Referer", "https://music.163.com/");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    if (!cookie.isEmpty())
        request.setRawHeader("Cookie", cookie.toUtf8());
    request.setTransferTimeout(12000);
    return request;
}
}

void NeteaseProvider::search(const QString &keyword, int limit)
{
    QUrl url(QStringLiteral("https://music.163.com/api/search/get/web"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("s"), keyword);
    query.addQueryItem(QStringLiteral("type"), QStringLiteral("1"));
    query.addQueryItem(QStringLiteral("limit"), QString::number(limit));
    url.setQuery(query);

    QNetworkReply *reply = m_nam->get(makeRequest(url, cookie()));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit searchFailed(QStringLiteral("网易云搜索失败：") + reply->errorString());
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray songs =
            root.value(QStringLiteral("result")).toObject().value(QStringLiteral("songs")).toArray();

        QList<OnlineSong> result;
        for (const QJsonValue &value : songs) {
            const QJsonObject item = value.toObject();
            OnlineSong song;
            song.id = QString::number(static_cast<qint64>(item.value(QStringLiteral("id")).toDouble()));
            song.title = cleanText(item.value(QStringLiteral("name")).toString());
            const QJsonObject albumObj = item.value(QStringLiteral("album")).toObject();
            song.album = cleanText(albumObj.value(QStringLiteral("name")).toString());
            song.coverUrl = albumObj.value(QStringLiteral("picUrl")).toString().trimmed();
            if (song.coverUrl.isEmpty()) {
                song.coverUrl = albumObj.value(QStringLiteral("artist")).toObject()
                                    .value(QStringLiteral("img1v1Url")).toString().trimmed();
            }
            if (song.coverUrl.startsWith(QStringLiteral("http://")))
                song.coverUrl.replace(0, 7, QStringLiteral("https://"));

            QStringList artists;
            for (const QJsonValue &artist : item.value(QStringLiteral("artists")).toArray())
                artists << artist.toObject().value(QStringLiteral("name")).toString();
            song.artist = cleanText(artists.join(QStringLiteral(" / ")));

            song.durationSec = item.value(QStringLiteral("duration")).toInt() / 1000;
            if (!song.id.isEmpty() && !song.title.isEmpty())
                result << song;
        }
        emit searchFinished(result);
    });
}

void NeteaseProvider::resolveStreamUrl(const OnlineSong &song)
{
    // 登录了就走会员取流接口，能拿到会员歌的真实地址。
    if (!cookie().isEmpty()) {
        QUrl url(QStringLiteral("https://music.163.com/api/song/enhance/player/url"));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("ids"), QStringLiteral("[") + song.id + QStringLiteral("]"));
        query.addQueryItem(QStringLiteral("br"), QStringLiteral("320000"));
        url.setQuery(query);

        QNetworkReply *reply = m_nam->get(makeRequest(url, cookie()));
        connect(reply, &QNetworkReply::finished, this, [this, reply, song]() {
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) {
                resolvePublic(song);
                return;
            }
            const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
            const QJsonArray data = root.value(QStringLiteral("data")).toArray();
            QString streamUrl;
            if (!data.isEmpty())
                streamUrl = data.at(0).toObject().value(QStringLiteral("url")).toString();
            if (streamUrl.isEmpty()) {
                // 会员接口没给地址（登录失效/没会员/接口受限），先回退公开地址，
                // 免费歌照样能播，只有真的拿不到时才提示。
                resolvePublic(song);
                return;
            }
            else
                emit streamUrlReady(song.id, streamUrl);
        });
        return;
    }

    resolvePublic(song);
}

void NeteaseProvider::resolvePublic(const OnlineSong &song)
{
    // 网易云有个很省事的公开播放地址，会 302 到真实 mp3；VIP/版权歌会跳到 404 页面。
    // 注意这里用 http：真实 mp3 地址是 http 的，https 的 outer 地址跳过去就成了
    // https→http 的降级跳转，会被 Qt 的 NoLessSafeRedirectPolicy 拦下当成失败。
    const QUrl url(QStringLiteral("http://music.163.com/song/media/outer/url?id=%1.mp3").arg(song.id));
    QNetworkRequest request = makeRequest(url, cookie());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = m_nam->get(request);

    connect(reply, &QNetworkReply::readyRead, this, [this, reply, song]() {
        if (reply->property("resolved").toBool())
            return;
        reply->setProperty("resolved", true);

        const QString finalUrl = reply->url().toString();
        reply->abort();

        if (finalUrl.isEmpty() || finalUrl.contains(QStringLiteral("/404")))
            emit streamUrlFailed(song.id, QStringLiteral("该歌曲无法直接播放，可能需要登录或会员（网易云）"));
        else
            emit streamUrlReady(song.id, finalUrl);
    });

    connect(reply, &QNetworkReply::finished, this, [this, reply, song]() {
        if (!reply->property("resolved").toBool()) {
            const QString finalUrl = reply->url().toString();
            if (reply->error() != QNetworkReply::NoError || finalUrl.contains(QStringLiteral("/404")))
                emit streamUrlFailed(song.id, QStringLiteral("该歌曲无法直接播放，可能需要登录或会员（网易云）"));
            else
                emit streamUrlReady(song.id, finalUrl);
        }
        reply->deleteLater();
    });
}

void NeteaseProvider::fetchLyrics(const OnlineSong &song)
{
    QUrl url(QStringLiteral("https://music.163.com/api/song/lyric"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("id"), song.id);
    query.addQueryItem(QStringLiteral("lv"), QStringLiteral("-1"));
    query.addQueryItem(QStringLiteral("kv"), QStringLiteral("-1"));
    query.addQueryItem(QStringLiteral("tv"), QStringLiteral("-1"));
    url.setQuery(query);

    QNetworkReply *reply = m_nam->get(makeRequest(url, cookie()));
    connect(reply, &QNetworkReply::finished, this, [this, reply, song]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit lyricsFailed(song.id, QStringLiteral("歌词请求失败"));
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        QString lrc = root.value(QStringLiteral("lrc")).toObject().value(QStringLiteral("lyric")).toString();
        if (lrc.trimmed().isEmpty()) {
            emit lyricsFailed(song.id, QStringLiteral("暂无歌词"));
            return;
        }
        emit lyricsReady(song.id, lrc);
    });
}
