#include "playlistmanager.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace {
constexpr int kMaxRecentTracks = 50;

const QStringList kDefaultAccents{
    QStringLiteral("#4F46E5"),
    QStringLiteral("#0D9488"),
    QStringLiteral("#D97706"),
    QStringLiteral("#7C3AED"),
    QStringLiteral("#0284C7"),
    QStringLiteral("#E11D48"),
};
} // namespace

PlaylistManager::PlaylistManager(QObject *parent)
    : QObject(parent)
{
    ensureSystemPlaylists();
}

QString PlaylistManager::storagePath() const
{
    if (!m_customPath.isEmpty())
        return m_customPath;
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dirPath);
    return QDir(dirPath).filePath(QStringLiteral("playlists.json"));
}

void PlaylistManager::ensureSystemPlaylists()
{
    const bool hasFav = indexOfPlaylist(kFavoritesId) >= 0;
    const bool hasRecent = indexOfPlaylist(kRecentId) >= 0;

    if (!hasFav) {
        Playlist fav;
        fav.id = kFavoritesId;
        fav.name = QStringLiteral("我喜欢的音乐");
        fav.description = QStringLiteral("红心收藏的心动旋律，随时重温。");
        fav.accentColorHex = QStringLiteral("#FA2D48");
        fav.isSystem = true;
        fav.createdAt = 1;
        m_playlists.prepend(fav);
    }

    if (!hasRecent) {
        Playlist recent;
        recent.id = kRecentId;
        recent.name = QStringLiteral("最近播放");
        recent.description = QStringLiteral("自动记录最近播放的 50 首曲目。");
        recent.accentColorHex = QStringLiteral("#D97706");
        recent.isSystem = true;
        recent.createdAt = 2;
        const int insertPos = indexOfPlaylist(kFavoritesId) >= 0 ? 1 : 0;
        m_playlists.insert(insertPos, recent);
    }
}

void PlaylistManager::load()
{
    if (m_demoMode)
        return;

    QFile file(storagePath());
    if (!file.open(QIODevice::ReadOnly)) {
        ensureSystemPlaylists();
        emit playlistsChanged();
        return;
    }

    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    file.close();

    m_playlists.clear();
    for (const QJsonValue &pv : root.value(QStringLiteral("playlists")).toArray()) {
        const QJsonObject obj = pv.toObject();
        Playlist pl;
        pl.id = obj.value(QStringLiteral("id")).toString();
        pl.name = obj.value(QStringLiteral("name")).toString();
        pl.description = obj.value(QStringLiteral("description")).toString();
        pl.accentColorHex = obj.value(QStringLiteral("accentColorHex")).toString();
        pl.isSystem = obj.value(QStringLiteral("isSystem")).toBool();
        pl.createdAt = static_cast<qint64>(obj.value(QStringLiteral("createdAt")).toDouble());
        if (pl.id.isEmpty() || pl.name.isEmpty())
            continue;
        for (const QJsonValue &tv : obj.value(QStringLiteral("tracks")).toArray()) {
            const Track t = Track::fromJson(tv.toObject());
            if (t.isValid())
                pl.tracks.append(t);
        }
        m_playlists.append(pl);
    }

    ensureSystemPlaylists();
    emit playlistsChanged();
}

void PlaylistManager::save() const
{
    if (m_demoMode)
        return;

    QJsonArray arr;
    for (const Playlist &pl : m_playlists) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), pl.id);
        obj.insert(QStringLiteral("name"), pl.name);
        obj.insert(QStringLiteral("description"), pl.description);
        obj.insert(QStringLiteral("accentColorHex"), pl.accentColorHex);
        obj.insert(QStringLiteral("isSystem"), pl.isSystem);
        obj.insert(QStringLiteral("createdAt"), pl.createdAt);
        QJsonArray tracksArr;
        for (const Track &t : pl.tracks)
            tracksArr.append(t.toJson());
        obj.insert(QStringLiteral("tracks"), tracksArr);
        arr.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("playlists"), arr);

    QSaveFile file(storagePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        file.commit();
    }
}

int PlaylistManager::indexOfPlaylist(const QString &id) const
{
    for (int i = 0; i < m_playlists.size(); ++i) {
        if (m_playlists.at(i).id == id)
            return i;
    }
    return -1;
}

const Playlist *PlaylistManager::findPlaylist(const QString &id) const
{
    const int idx = indexOfPlaylist(id);
    return idx >= 0 ? &m_playlists.at(idx) : nullptr;
}

QVector<Playlist> PlaylistManager::userPlaylists() const
{
    QVector<Playlist> out;
    for (const Playlist &pl : m_playlists) {
        if (!pl.isSystem)
            out.append(pl);
    }
    return out;
}

QString PlaylistManager::createPlaylist(const QString &name,
                                        const QString &description,
                                        const QString &accentColorHex)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return QString();

    Playlist pl;
    pl.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    pl.name = trimmed;
    pl.description = description.trimmed();
    pl.accentColorHex = accentColorHex.isEmpty()
                            ? kDefaultAccents.at(m_playlists.size() % kDefaultAccents.size())
                            : accentColorHex;
    pl.isSystem = false;
    pl.createdAt = QDateTime::currentMSecsSinceEpoch();

    m_playlists.append(pl);
    save();
    emit playlistsChanged();
    return pl.id;
}

bool PlaylistManager::updatePlaylist(const QString &id,
                                     const QString &name,
                                     const QString &description,
                                     const QString &accentColorHex)
{
    const int idx = indexOfPlaylist(id);
    if (idx < 0 || m_playlists.at(idx).isSystem)
        return false;
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return false;

    Playlist &pl = m_playlists[idx];
    pl.name = trimmed;
    pl.description = description.trimmed();
    if (!accentColorHex.isEmpty())
        pl.accentColorHex = accentColorHex;

    save();
    emit playlistsChanged();
    emit playlistContentChanged(id);
    return true;
}

bool PlaylistManager::deletePlaylist(const QString &id)
{
    const int idx = indexOfPlaylist(id);
    if (idx < 0 || m_playlists.at(idx).isSystem)
        return false;

    m_playlists.removeAt(idx);
    save();
    emit playlistsChanged();
    return true;
}

bool PlaylistManager::addTrack(const QString &playlistId, const Track &track)
{
    if (!track.isValid())
        return false;
    const int idx = indexOfPlaylist(playlistId);
    if (idx < 0)
        return false;

    Playlist &pl = m_playlists[idx];
    for (const Track &existing : pl.tracks) {
        if (existing.id == track.id)
            return false;
    }

    pl.tracks.append(track);
    save();
    emit playlistContentChanged(playlistId);
    if (playlistId == kFavoritesId)
        emit favoritesChanged(track.id, true);
    return true;
}

int PlaylistManager::addTracks(const QString &playlistId, const QVector<Track> &tracks)
{
    const int idx = indexOfPlaylist(playlistId);
    if (idx < 0)
        return 0;

    Playlist &pl = m_playlists[idx];
    int added = 0;
    for (const Track &track : tracks) {
        if (!track.isValid())
            continue;
        bool exists = false;
        for (const Track &existing : pl.tracks) {
            if (existing.id == track.id) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            pl.tracks.append(track);
            ++added;
        }
    }

    if (added > 0) {
        save();
        emit playlistContentChanged(playlistId);
    }
    return added;
}

bool PlaylistManager::removeTrackAt(const QString &playlistId, int index)
{
    const int idx = indexOfPlaylist(playlistId);
    if (idx < 0)
        return false;

    Playlist &pl = m_playlists[idx];
    if (index < 0 || index >= pl.tracks.size())
        return false;

    const QString removedId = pl.tracks.at(index).id;
    pl.tracks.removeAt(index);
    save();
    emit playlistContentChanged(playlistId);
    if (playlistId == kFavoritesId)
        emit favoritesChanged(removedId, false);
    return true;
}

bool PlaylistManager::moveTrack(const QString &playlistId, int fromIndex, int toIndex)
{
    const int idx = indexOfPlaylist(playlistId);
    if (idx < 0)
        return false;

    Playlist &pl = m_playlists[idx];
    const int n = pl.tracks.size();
    if (fromIndex < 0 || fromIndex >= n || toIndex < 0 || toIndex >= n || fromIndex == toIndex)
        return false;

    const Track moved = pl.tracks.takeAt(fromIndex);
    pl.tracks.insert(toIndex, moved);
    save();
    emit playlistContentChanged(playlistId);
    return true;
}

bool PlaylistManager::clearPlaylist(const QString &playlistId)
{
    const int idx = indexOfPlaylist(playlistId);
    if (idx < 0)
        return false;

    m_playlists[idx].tracks.clear();
    save();
    emit playlistContentChanged(playlistId);
    return true;
}

bool PlaylistManager::isFavorite(const QString &trackId) const
{
    const Playlist *fav = findPlaylist(kFavoritesId);
    if (!fav)
        return false;
    for (const Track &t : fav->tracks) {
        if (t.id == trackId)
            return true;
    }
    return false;
}

bool PlaylistManager::toggleFavorite(const Track &track)
{
    if (!track.isValid())
        return false;
    const int idx = indexOfPlaylist(kFavoritesId);
    if (idx < 0)
        return false;

    Playlist &fav = m_playlists[idx];
    for (int i = 0; i < fav.tracks.size(); ++i) {
        if (fav.tracks.at(i).id == track.id) {
            fav.tracks.removeAt(i);
            save();
            emit playlistContentChanged(kFavoritesId);
            emit favoritesChanged(track.id, false);
            return false;
        }
    }

    fav.tracks.prepend(track);
    save();
    emit playlistContentChanged(kFavoritesId);
    emit favoritesChanged(track.id, true);
    return true;
}

void PlaylistManager::recordRecentPlay(const Track &track)
{
    if (!track.isValid())
        return;
    const int idx = indexOfPlaylist(kRecentId);
    if (idx < 0)
        return;

    Playlist &recent = m_playlists[idx];
    for (int i = recent.tracks.size() - 1; i >= 0; --i) {
        if (recent.tracks.at(i).id == track.id)
            recent.tracks.removeAt(i);
    }
    recent.tracks.prepend(track);
    while (recent.tracks.size() > kMaxRecentTracks)
        recent.tracks.removeLast();

    save();
    emit playlistContentChanged(kRecentId);
}
