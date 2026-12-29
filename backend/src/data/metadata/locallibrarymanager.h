#pragma once

#include <QObject>
#include <QStringList>
#include <QVector>

#include "track.h"

class LocalLibraryManager : public QObject
{
    Q_OBJECT

public:
    explicit LocalLibraryManager(QObject *parent = nullptr);

    void load();
    void save() const;

    const QVector<Track> &tracks() const { return m_tracks; }
    const QStringList &folders() const { return m_folders; }
    qint64 totalDurationSec() const;

    int addFolder(const QString &dirPath);
    int addFiles(const QStringList &filePaths);
    void removeFolder(const QString &dirPath);
    void removeTrack(const QString &trackId);
    void rescanAll();
    void clearAll();

    void updateTrackMetadata(const Track &track);
    QVector<Track> search(const QString &keyword) const;
    Track findById(const QString &trackId) const;

    // 供演示与布局验收注入内存曲目（不写磁盘）
    void setDemoTracks(const QVector<Track> &tracks);

signals:
    void libraryChanged();
    void scanProgress(int current, int total);
    void scanFinished(int addedCount);

private:
    QString storagePath() const;
    int indexOfTrack(const QString &trackId) const;
    int scanPaths(const QStringList &filePaths);

    QStringList m_folders;
    QVector<Track> m_tracks;
    bool m_demoMode = false;
};
