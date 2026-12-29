#include "locallibrarymanager.h"
#include "localmetadatareader.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>

LocalLibraryManager::LocalLibraryManager(QObject *parent)
    : QObject(parent)
{
}

QString LocalLibraryManager::storagePath() const
{
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dirPath);
    return QDir(dirPath).filePath(QStringLiteral("local_library.json"));
}

void LocalLibraryManager::load()
{
    if (m_demoMode)
        return;

    QFile file(storagePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    file.close();

    m_folders.clear();
    for (const QJsonValue &v : root.value(QStringLiteral("folders")).toArray()) {
        const QString f = v.toString().trimmed();
        if (!f.isEmpty() && !m_folders.contains(f))
            m_folders.append(f);
    }

    m_tracks.clear();
    QSet<QString> seenIds;
    for (const QJsonValue &v : root.value(QStringLiteral("tracks")).toArray()) {
        const Track t = Track::fromJson(v.toObject());
        if (!t.isValid() || seenIds.contains(t.id))
            continue;
        if (t.isLocal() && !QFileInfo::exists(t.filePath))
            continue;
        seenIds.insert(t.id);
        m_tracks.append(t);
    }

    emit libraryChanged();
}

void LocalLibraryManager::save() const
{
    if (m_demoMode)
        return;

    QJsonObject root;
    QJsonArray foldersArr;
    for (const QString &f : m_folders)
        foldersArr.append(f);
    root.insert(QStringLiteral("folders"), foldersArr);

    QJsonArray tracksArr;
    for (const Track &t : m_tracks)
        tracksArr.append(t.toJson());
    root.insert(QStringLiteral("tracks"), tracksArr);

    QSaveFile file(storagePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        file.commit();
    }
}

qint64 LocalLibraryManager::totalDurationSec() const
{
    qint64 totalMs = 0;
    for (const Track &t : m_tracks)
        totalMs += std::max(0, t.durationMs);
    return totalMs / 1000;
}

int LocalLibraryManager::indexOfTrack(const QString &trackId) const
{
    for (int i = 0; i < m_tracks.size(); ++i) {
        if (m_tracks.at(i).id == trackId)
            return i;
    }
    return -1;
}

int LocalLibraryManager::scanPaths(const QStringList &filePaths)
{
    const int total = filePaths.size();
    int added = 0;
    QSet<QString> existing;
    for (const Track &t : m_tracks)
        existing.insert(t.id);

    for (int i = 0; i < total; ++i) {
        const QString &fp = filePaths.at(i);
        if (!LocalMetadataReader::isSupportedAudioFile(fp))
            continue;
        const QFileInfo info(fp);
        if (!info.exists() || !info.isFile())
            continue;
        const QString canonical = info.canonicalFilePath().isEmpty()
                                      ? QDir::cleanPath(info.absoluteFilePath())
                                      : info.canonicalFilePath();
        const QString id = QStringLiteral("local:") + canonical;
        if (!existing.contains(id)) {
            const Track t = LocalMetadataReader::readTrackMetadata(canonical);
            if (t.isValid()) {
                m_tracks.append(t);
                existing.insert(t.id);
                ++added;
            }
        }
        if ((i + 1) % 8 == 0 || i + 1 == total) {
            emit scanProgress(i + 1, total);
            QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        }
    }

    return added;
}

int LocalLibraryManager::addFolder(const QString &dirPath)
{
    const QString clean = QDir::cleanPath(dirPath);
    if (clean.isEmpty() || !QDir(clean).exists())
        return 0;

    if (!m_folders.contains(clean))
        m_folders.append(clean);

    QStringList files;
    QDirIterator it(clean, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString fp = it.next();
        if (LocalMetadataReader::isSupportedAudioFile(fp))
            files.append(fp);
    }

    const int added = scanPaths(files);
    save();
    emit libraryChanged();
    emit scanFinished(added);
    return added;
}

int LocalLibraryManager::addFiles(const QStringList &filePaths)
{
    const int added = scanPaths(filePaths);
    if (added > 0) {
        save();
        emit libraryChanged();
    }
    emit scanFinished(added);
    return added;
}

void LocalLibraryManager::removeFolder(const QString &dirPath)
{
    const QString clean = QDir::cleanPath(dirPath);
    m_folders.removeAll(clean);
    save();
    emit libraryChanged();
}

void LocalLibraryManager::removeTrack(const QString &trackId)
{
    const int idx = indexOfTrack(trackId);
    if (idx < 0)
        return;
    m_tracks.removeAt(idx);
    save();
    emit libraryChanged();
}

void LocalLibraryManager::rescanAll()
{
    // 先移除已失效的本地文件
    bool changed = false;
    for (int i = m_tracks.size() - 1; i >= 0; --i) {
        const Track &t = m_tracks.at(i);
        if (t.isLocal() && !QFileInfo::exists(t.filePath)) {
            m_tracks.removeAt(i);
            changed = true;
        }
    }

    QStringList files;
    for (const QString &folder : m_folders) {
        if (!QDir(folder).exists())
            continue;
        QDirIterator it(folder, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString fp = it.next();
            if (LocalMetadataReader::isSupportedAudioFile(fp))
                files.append(fp);
        }
    }

    const int added = scanPaths(files);
    if (added > 0 || changed) {
        save();
        emit libraryChanged();
    }
    emit scanFinished(added);
}

void LocalLibraryManager::clearAll()
{
    m_folders.clear();
    m_tracks.clear();
    save();
    emit libraryChanged();
}

void LocalLibraryManager::updateTrackMetadata(const Track &track)
{
    const int idx = indexOfTrack(track.id);
    if (idx < 0)
        return;
    Track &target = m_tracks[idx];
    bool updated = false;
    if (target.durationMs <= 0 && track.durationMs > 0) {
        target.durationMs = track.durationMs;
        updated = true;
    }
    if (target.artist.isEmpty() && !track.artist.isEmpty()) {
        target.artist = track.artist;
        updated = true;
    }
    if (target.album.isEmpty() && !track.album.isEmpty()) {
        target.album = track.album;
        updated = true;
    }
    if (updated) {
        save();
        emit libraryChanged();
    }
}

QVector<Track> LocalLibraryManager::search(const QString &keyword) const
{
    const QString kw = keyword.trimmed().toLower();
    if (kw.isEmpty())
        return m_tracks;

    QVector<Track> out;
    for (const Track &t : m_tracks) {
        if (t.title.toLower().contains(kw)
            || t.artist.toLower().contains(kw)
            || t.album.toLower().contains(kw)
            || QFileInfo(t.filePath).fileName().toLower().contains(kw)) {
            out.append(t);
        }
    }
    return out;
}

Track LocalLibraryManager::findById(const QString &trackId) const
{
    const int idx = indexOfTrack(trackId);
    return idx >= 0 ? m_tracks.at(idx) : Track();
}

void LocalLibraryManager::setDemoTracks(const QVector<Track> &tracks)
{
    m_demoMode = true;
    m_tracks = tracks;
    emit libraryChanged();
}
