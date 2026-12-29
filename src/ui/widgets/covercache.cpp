#include "covercache.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QUrl>

#include "data/metadata/localmetadatareader.h"
#include "ui/theme/thememanager.h"

CoverCache::CoverCache(QNetworkAccessManager *nam, QObject *parent)
    : QObject(parent)
    , m_nam(nam)
{
}

QPixmap CoverCache::roundPixmap(const QImage &src, int size, int radius)
{
    const qreal dpr = 2.0;
    const int px = qMax(1, int(size * dpr));
    QPixmap out(px, px);
    out.fill(Qt::transparent);
    out.setDevicePixelRatio(dpr);

    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, size, size), radius, radius);
    p.setClipPath(clip);

    const QImage scaled = src.scaled(px, px, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    const int ox = (scaled.width() - px) / 2;
    const int oy = (scaled.height() - px) / 2;
    p.drawImage(QRectF(0, 0, size, size), scaled, QRectF(ox, oy, px, px));
    return out;
}

QPixmap CoverCache::coverFor(const Track &track, int size, int radius)
{
    if (!track.id.isEmpty() && m_images.contains(track.id)) {
        return roundPixmap(m_images.value(track.id), size, radius);
    }

    if (track.isLocal() && !track.filePath.isEmpty()) {
        const QImage img = LocalMetadataReader::extractCoverImage(track.filePath);
        if (!img.isNull()) {
            m_images.insert(track.id, img);
            return roundPixmap(img, size, radius);
        }
    } else if (track.isOnline() && !track.coverUrl.isEmpty() && m_nam) {
        fetchRemote(track.id, track.coverUrl);
    }

    const QImage fallback = ThemeManager::generateFallbackCover(track.title, track.displayArtist(), qMax(120, size * 2));
    return roundPixmap(fallback, size, radius);
}

void CoverCache::fetchRemote(const QString &trackId, const QString &url)
{
    if (trackId.isEmpty() || url.isEmpty() || m_inflight.contains(trackId))
        return;
    m_inflight.insert(trackId);

    QNetworkRequest req((QUrl(url)));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout(10000);
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, trackId]() {
        reply->deleteLater();
        m_inflight.remove(trackId);
        if (reply->error() != QNetworkReply::NoError)
            return;
        QImage img;
        if (img.loadFromData(reply->readAll())) {
            m_images.insert(trackId, img);
            emit coverLoaded(trackId);
        }
    });
}

void CoverCache::clearGenerated()
{
    // 真实封面保留在缓存中，生成式封面实时随主题重绘
}
