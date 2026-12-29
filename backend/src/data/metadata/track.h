#pragma once

#include <QJsonObject>
#include <QMetaType>
#include <QString>

#include "services/online/onlinesong.h"

struct Track
{
    enum class SourceType {
        Local,
        Online
    };

    QString id;
    SourceType sourceType = SourceType::Local;
    QString title;
    QString artist;
    QString album;
    int durationMs = 0;

    // 本地音源字段
    QString filePath;
    QString coverCachePath;
    bool hasEmbeddedCover = false;

    // 在线音源字段
    QString providerKey;
    QString onlineId;
    QString coverUrl;

    qint64 addedAt = 0;

    bool isValid() const { return !id.isEmpty() && !title.isEmpty(); }
    bool isLocal() const { return sourceType == SourceType::Local; }
    bool isOnline() const { return sourceType == SourceType::Online; }

    QString displayArtist() const
    {
        return artist.isEmpty() ? QStringLiteral("未知艺术家") : artist;
    }

    QString displayAlbum() const
    {
        return album.isEmpty() ? (isLocal() ? QStringLiteral("本地音乐") : QStringLiteral("未知专辑"))
                               : album;
    }

    QString subtitle() const
    {
        if (album.isEmpty())
            return displayArtist();
        return displayArtist() + QStringLiteral(" · ") + album;
    }

    OnlineSong toOnlineSong() const;
    QJsonObject toJson() const;
    static Track fromJson(const QJsonObject &obj);
    static Track fromOnlineSong(const QString &providerKey, const OnlineSong &song);
};

Q_DECLARE_METATYPE(Track)
