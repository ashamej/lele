#pragma once

#include <QColor>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QString>
#include <QVector>

#include "core/lyrics/lyricparser.h"
#include "data/metadata/track.h"

class QAudioOutput;
class QMediaPlayer;
class QNetworkAccessManager;
class OnlineProvider;
class PlaylistManager;
class LocalLibraryManager;
class WebLoginWindow;

class PlaybackController : public QObject
{
    Q_OBJECT

public:
    enum class PlayMode {
        Sequential,
        LoopAll,
        RepeatOne,
        Shuffle
    };

    explicit PlaybackController(QNetworkAccessManager *nam,
                                LocalLibraryManager *library,
                                PlaylistManager *playlists,
                                QObject *parent = nullptr);

    // 播放队列与控制
    void playTrackList(const QVector<Track> &tracks, int startIndex = 0);
    void playSingle(const Track &track);
    void playQueueIndex(int index);
    void enqueueNext(const Track &track);
    void appendToQueue(const Track &track);
    void removeFromQueue(int index);
    void clearQueue();

    void togglePlayPause();
    void play();
    void pause();
    void stop();
    void next();
    void previous();
    void seekTo(qint64 ms);
    void seekRelative(qint64 deltaMs);

    void setVolume(int percent);
    int volume() const { return m_volumePercent; }
    void toggleMute();
    bool isMuted() const { return m_muted; }

    void setPlayMode(PlayMode mode);
    void cyclePlayMode();
    PlayMode playMode() const { return m_playMode; }

    // 歌词
    bool loadExternalLyricFile(const QString &lrcPath);
    const QVector<LyricLine> &lyrics() const { return m_lyrics; }
    QString lyricHint() const { return m_lyricHint; }

    // 当前状态
    const QVector<Track> &queue() const { return m_queue; }
    int queueIndex() const { return m_queueIndex; }
    Track currentTrack() const;
    const QImage &currentCover() const { return m_currentCover; }
    const QColor &currentAccent() const { return m_currentAccent; }
    bool isPlaying() const { return m_isPlaying; }
    qint64 position() const;
    qint64 duration() const;

    // 在线音源管理（完全复用同伴后端）
    OnlineProvider *provider(const QString &key) const;
    QStringList providerKeys() const;
    bool isPlatformLoggedIn(const QString &key) const;
    void loginOrManagePlatform(const QString &key, QWidget *parentWidget);
    void logoutPlatform(const QString &key);

    // 供布局验收注入演示播放状态
    void setDemoState(const Track &track,
                      const QImage &cover,
                      const QColor &accent,
                      const QVector<LyricLine> &lyrics,
                      qint64 positionMs,
                      qint64 durationMs);

signals:
    void currentTrackChanged(const Track &track);
    void currentCoverChanged(const QImage &cover, const QColor &accent);
    void lyricsChanged(const QVector<LyricLine> &lines, const QString &hint);
    void playbackStateChanged(bool playing);
    void positionChanged(qint64 ms);
    void durationChanged(qint64 ms);
    void volumeChanged(int percent, bool muted);
    void playModeChanged(PlaybackController::PlayMode mode);
    void queueChanged();
    void statusMessage(const QString &text);
    void errorOccurred(const QString &message);
    void loginStateChanged();

private:
    void setupProviders();
    void loadCookies();
    void applyCookiesToProviders();
    void startWebLogin(const QString &key);
    void startTrack(const Track &track);
    void loadLocalLyrics(const QString &audioPath);
    void setCover(const QImage &img, const Track &track);
    void fetchOnlineCover(const QString &trackId, const QString &url);
    void handleMediaStatusChanged(int status);
    void handleMetaDataChanged();
    int chooseNextIndex(bool fromAutoEnd) const;

    QNetworkAccessManager *m_nam = nullptr;
    LocalLibraryManager *m_library = nullptr;
    PlaylistManager *m_playlists = nullptr;
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;

    QHash<QString, OnlineProvider *> m_providers;
    QHash<QString, QString> m_cookies;
    WebLoginWindow *m_webLogin = nullptr;

    QVector<Track> m_queue;
    int m_queueIndex = -1;
    QVector<LyricLine> m_lyrics;
    QString m_lyricHint;

    QImage m_currentCover;
    QColor m_currentAccent;
    QString m_pendingOnlineId;
    QString m_lastActivateId;
    qint64 m_lastActivateAt = 0;

    PlayMode m_playMode = PlayMode::LoopAll;
    int m_volumePercent = 80;
    bool m_muted = false;
    bool m_isPlaying = false;
    bool m_demoMode = false;
    qint64 m_demoPos = 0;
    qint64 m_demoDur = 0;
};
