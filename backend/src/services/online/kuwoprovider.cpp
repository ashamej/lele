#include "kuwoprovider.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QStringList>
#include <QtMath>

namespace {
const char *kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/120.0 Safari/537.36";

QNetworkRequest makeRequest(const QUrl &url, const char *referer, const QString &cookie)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kUserAgent));
    request.setRawHeader("Referer", referer);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    if (!cookie.isEmpty())
        request.setRawHeader("Cookie", cookie.toUtf8());
    request.setTransferTimeout(12000);
    return request;
}
}

void KuwoProvider::search(const QString &keyword, int limit)
{
    QUrl url(QStringLiteral("https://search.kuwo.cn/r.s"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("all"), keyword);
    query.addQueryItem(QStringLiteral("ft"), QStringLiteral("music"));
    query.addQueryItem(QStringLiteral("itemset"), QStringLiteral("web_2013"));
    query.addQueryItem(QStringLiteral("client"), QStringLiteral("kt"));
    query.addQueryItem(QStringLiteral("pn"), QStringLiteral("0"));
    query.addQueryItem(QStringLiteral("rn"), QString::number(limit));
    query.addQueryItem(QStringLiteral("rformat"), QStringLiteral("json"));
    query.addQueryItem(QStringLiteral("encoding"), QStringLiteral("utf8"));
    url.setQuery(query);

    QNetworkReply *reply = m_nam->get(makeRequest(url, "https://www.kuwo.cn/", cookie()));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit searchFailed(QStringLiteral("酷我搜索失败：") + reply->errorString());
            return;
        }
        emit searchFinished(parseSearch(QString::fromUtf8(reply->readAll())));
    });
}

// 酷我这个接口返回的是单引号包裹的类 JSON，直接当 JSON 解析会失败，
// 所以按对象切开，再用正则逐个取字段，够用也稳。
QList<OnlineSong> KuwoProvider::parseSearch(const QString &raw)
{
    QList<OnlineSong> songs;

    auto field = [](const QString &chunk, const QString &name) {
        const QRegularExpression re(QStringLiteral("'") + name + QStringLiteral("':'([^']*)'"));
        const QRegularExpressionMatch match = re.match(chunk);
        return match.hasMatch() ? match.captured(1) : QString();
    };

    // 不按方括号截断整个数组：歌名/专辑里带 ] 会把后面的结果全切掉。
    // 每条都从它的 MUSICRID 开始，到下一条 MUSICRID 之前算一块，逐块取字段。
    const QRegularExpression ridRe(QStringLiteral("'MUSICRID':'(MUSIC_\\d+)'"));
    QList<int> starts;
    QStringList ids;
    QRegularExpressionMatchIterator it = ridRe.globalMatch(raw);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        starts.append(match.capturedStart());
        ids.append(match.captured(1));
    }

    for (int i = 0; i < ids.size(); ++i) {
        const int from = starts.at(i);
        const int to = (i + 1 < starts.size()) ? starts.at(i + 1) : raw.size();
        const QString chunk = raw.mid(from, to - from);

        OnlineSong song;
        song.id = ids.at(i);
        song.id.remove(QStringLiteral("MUSIC_"));
        song.title = cleanText(field(chunk, QStringLiteral("NAME")));
        song.artist = cleanText(field(chunk, QStringLiteral("ARTIST")));
        song.album = cleanText(field(chunk, QStringLiteral("ALBUM")));
        song.durationSec = field(chunk, QStringLiteral("DURATION")).toInt();
        QString cover = cleanText(field(chunk, QStringLiteral("web_albumpic_short")));
        if (cover.isEmpty())
            cover = cleanText(field(chunk, QStringLiteral("hts_MVPIC")));
        if (!cover.isEmpty()) {
            if (!cover.startsWith(QStringLiteral("http"))) {
                if (cover.startsWith(QLatin1Char('/')))
                    cover.remove(0, 1);
                cover = QStringLiteral("https://img4.kuwo.cn/star/albumcover/") + cover;
            }
            song.coverUrl = cover;
        }

        if (!song.id.isEmpty() && !song.title.isEmpty())
            songs << song;
    }
    return songs;
}

void KuwoProvider::resolveStreamUrl(const OnlineSong &song)
{
    QUrl url(QStringLiteral("https://antiserver.kuwo.cn/anti.s"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("type"), QStringLiteral("convert_url"));
    query.addQueryItem(QStringLiteral("format"), QStringLiteral("mp3"));
    query.addQueryItem(QStringLiteral("response"), QStringLiteral("url"));
    query.addQueryItem(QStringLiteral("rid"), QStringLiteral("MUSIC_") + song.id);
    url.setQuery(query);

    QNetworkReply *reply = m_nam->get(makeRequest(url, "https://www.kuwo.cn/", cookie()));
    connect(reply, &QNetworkReply::finished, this, [this, reply, song]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit streamUrlFailed(song.id, QStringLiteral("酷我取播放地址失败"));
            return;
        }
        const QString streamUrl = QString::fromUtf8(reply->readAll()).trimmed();
        if (streamUrl.startsWith(QStringLiteral("http")))
            emit streamUrlReady(song.id, streamUrl);
        else
            emit streamUrlFailed(song.id, QStringLiteral("酷我没有返回可播放的地址"));
    });
}

void KuwoProvider::fetchLyrics(const OnlineSong &song)
{
    QUrl url(QStringLiteral("https://m.kuwo.cn/newh5/singles/songinfoandlrc"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("musicId"), song.id);
    url.setQuery(query);

    QNetworkReply *reply = m_nam->get(makeRequest(url, "https://m.kuwo.cn/", cookie()));
    connect(reply, &QNetworkReply::finished, this, [this, reply, song]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit lyricsFailed(song.id, QStringLiteral("歌词请求失败"));
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray lines =
            root.value(QStringLiteral("data")).toObject().value(QStringLiteral("lrclist")).toArray();
        if (lines.isEmpty()) {
            emit lyricsFailed(song.id, QStringLiteral("暂无歌词"));
            return;
        }

        QString lrc;
        for (const QJsonValue &value : lines) {
            const QJsonObject line = value.toObject();
            const double seconds = line.value(QStringLiteral("time")).toString().toDouble();
            const QString text = line.value(QStringLiteral("lineLyric")).toString();
            const int totalMs = qRound(seconds * 1000.0);
            const int minutes = totalMs / 60000;
            const int secs = (totalMs % 60000) / 1000;
            const int cents = (totalMs % 1000) / 10;
            lrc += QStringLiteral("[%1:%2.%3]%4\n")
                       .arg(minutes, 2, 10, QLatin1Char('0'))
                       .arg(secs, 2, 10, QLatin1Char('0'))
                       .arg(cents, 2, 10, QLatin1Char('0'))
                       .arg(text);
        }
        emit lyricsReady(song.id, lrc);
    });
}
