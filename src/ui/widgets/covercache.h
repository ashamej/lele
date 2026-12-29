#pragma once

#include <QHash>
#include <QImage>
#include <QObject>
#include <QPixmap>
#include <QSet>
#include <QString>

#include "data/metadata/track.h"

class QNetworkAccessManager;

class CoverCache : public QObject
{
    Q_OBJECT

public:
    explicit CoverCache(QNetworkAccessManager *nam, QObject *parent = nullptr);

    QPixmap coverFor(const Track &track, int size, int radius);
    void clearGenerated();

signals:
    void coverLoaded(const QString &trackId);

private:
    static QPixmap roundPixmap(const QImage &src, int size, int radius);
    void fetchRemote(const QString &trackId, const QString &url);

    QNetworkAccessManager *m_nam = nullptr;
    QHash<QString, QImage> m_images;
    QSet<QString> m_inflight;
};
