#pragma once

#include <QObject>
#include <QString>
#include <QVector>

#include "data/metadata/track.h"

struct Playlist
{
    QString id;
    QString name;
    QString description;
    QString accentColorHex;
    bool isSystem = false;
    QVector<Track> tracks;
    qint64 createdAt = 0;

    qint64 totalDurationSec() const
    {
        qint64 totalMs = 0;
        for (const Track &t : tracks)
            totalMs += std::max(0, t.durationMs);
        return totalMs / 1000;
    }
};

class PlaylistManager : public QObject
{
    Q_OBJECT

public:
    static inline const QString kFavoritesId = QStringLiteral("favorites");
    static inline const QString kRecentId = QStringLiteral("recent");

    explicit PlaylistManager(QObject *parent = nullptr);

    void load();
    void save() const;
    void setDemoMode(bool enabled) { m_demoMode = enabled; }
    void setCustomStoragePath(const QString &path) { m_customPath = path; }

    const QVector<Playlist> &playlists() const { return m_playlists; }
    QVector<Playlist> userPlaylists() const;
    const Playlist *findPlaylist(const QString &id) const;

    QString createPlaylist(const QString &name,
                           const QString &description = QString(),
                           const QString &accentColorHex = QString());
    bool updatePlaylist(const QString &id,
                        const QString &name,
                        const QString &description,
                        const QString &accentColorHex);
    bool deletePlaylist(const QString &id);

    bool addTrack(const QString &playlistId, const Track &track);
    int addTracks(const QString &playlistId, const QVector<Track> &tracks);
    bool removeTrackAt(const QString &playlistId, int index);
    bool moveTrack(const QString &playlistId, int fromIndex, int toIndex);
    bool clearPlaylist(const QString &playlistId);

    bool isFavorite(const QString &trackId) const;
    bool toggleFavorite(const Track &track);
    void recordRecentPlay(const Track &track);

signals:
    void playlistsChanged();
    void playlistContentChanged(const QString &playlistId);
    void favoritesChanged(const QString &trackId, bool favorite);

private:
    void ensureSystemPlaylists();
    int indexOfPlaylist(const QString &id) const;
    QString storagePath() const;

    QVector<Playlist> m_playlists;
    QString m_customPath;
    bool m_demoMode = false;
};
