#include "track.h"

#include <QDateTime>

OnlineSong Track::toOnlineSong() const
{
    OnlineSong song;
    song.id = onlineId;
    song.title = title;
    song.artist = artist;
    song.album = album;
    song.coverUrl = coverUrl;
    song.durationSec = durationMs / 1000;
    return song;
}

QJsonObject Track::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("sourceType"),
               sourceType == SourceType::Local ? QStringLiteral("local") : QStringLiteral("online"));
    obj.insert(QStringLiteral("title"), title);
    obj.insert(QStringLiteral("artist"), artist);
    obj.insert(QStringLiteral("album"), album);
    obj.insert(QStringLiteral("durationMs"), durationMs);
    obj.insert(QStringLiteral("filePath"), filePath);
    obj.insert(QStringLiteral("coverCachePath"), coverCachePath);
    obj.insert(QStringLiteral("hasEmbeddedCover"), hasEmbeddedCover);
    obj.insert(QStringLiteral("providerKey"), providerKey);
    obj.insert(QStringLiteral("onlineId"), onlineId);
    obj.insert(QStringLiteral("coverUrl"), coverUrl);
    obj.insert(QStringLiteral("addedAt"), addedAt);
    return obj;
}

Track Track::fromJson(const QJsonObject &obj)
{
    Track t;
    t.id = obj.value(QStringLiteral("id")).toString();
    const QString src = obj.value(QStringLiteral("sourceType")).toString();
    t.sourceType = (src == QLatin1String("online")) ? SourceType::Online : SourceType::Local;
    t.title = obj.value(QStringLiteral("title")).toString();
    t.artist = obj.value(QStringLiteral("artist")).toString();
    t.album = obj.value(QStringLiteral("album")).toString();
    t.durationMs = obj.value(QStringLiteral("durationMs")).toInt();
    t.filePath = obj.value(QStringLiteral("filePath")).toString();
    t.coverCachePath = obj.value(QStringLiteral("coverCachePath")).toString();
    t.hasEmbeddedCover = obj.value(QStringLiteral("hasEmbeddedCover")).toBool();
    t.providerKey = obj.value(QStringLiteral("providerKey")).toString();
    t.onlineId = obj.value(QStringLiteral("onlineId")).toString();
    t.coverUrl = obj.value(QStringLiteral("coverUrl")).toString();
    t.addedAt = static_cast<qint64>(obj.value(QStringLiteral("addedAt")).toDouble());
    return t;
}

Track Track::fromOnlineSong(const QString &providerKey, const OnlineSong &song)
{
    Track t;
    t.sourceType = SourceType::Online;
    t.providerKey = providerKey;
    t.onlineId = song.id;
    t.id = QStringLiteral("online:%1:%2").arg(providerKey, song.id);
    t.title = song.title;
    t.artist = song.artist;
    t.album = song.album;
    t.coverUrl = song.coverUrl;
    t.durationMs = song.durationSec > 0 ? song.durationSec * 1000 : 0;
    t.addedAt = QDateTime::currentMSecsSinceEpoch();
    return t;
}
