#include "playbackcontroller.h"

#include <QAudioOutput>
#include <QDateTime>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSettings>
#include <QUrl>

#include "core/playlist/playlistmanager.h"
#include "data/metadata/locallibrarymanager.h"
#include "data/metadata/localmetadatareader.h"
#include "services/online/kuwoprovider.h"
#include "services/online/neteaseprovider.h"
#include "services/online/onlineprovider.h"
#include "services/online/qqprovider.h"
#include "ui/dialogs/webloginwindow.h"
#include "ui/theme/thememanager.h"

PlaybackController::PlaybackController(QNetworkAccessManager *nam,
                                       LocalLibraryManager *library,
                                       PlaylistManager *playlists,
                                       QObject *parent)
    : QObject(parent)
    , m_nam(nam)
    , m_library(library)
    , m_playlists(playlists)
{
    m_player = new QMediaPlayer(this);
    m_audio = new QAudioOutput(this);
    m_player->setAudioOutput(m_audio);

    QSettings settings;
    m_volumePercent = qBound(0, settings.value(QStringLiteral("player/volume"), 80).toInt(), 100);
    m_playMode = static_cast<PlayMode>(
        qBound(0, settings.value(QStringLiteral("player/mode"), int(PlayMode::LoopAll)).toInt(), 3));
    m_audio->setVolume(m_volumePercent / 100.0);

    connect(m_player, &QMediaPlayer::positionChanged, this, [this](qint64 ms) {
        if (!m_demoMode)
            emit positionChanged(ms);
    });
    connect(m_player, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
        if (m_demoMode)
            return;
        if (dur > 0 && m_queueIndex >= 0 && m_queueIndex < m_queue.size()) {
            if (m_queue[m_queueIndex].durationMs <= 0) {
                m_queue[m_queueIndex].durationMs = int(dur);
                if (m_library && m_queue[m_queueIndex].isLocal())
                    m_library->updateTrackMetadata(m_queue[m_queueIndex]);
            }
        }
        emit durationChanged(dur);
    });
    connect(m_player, &QMediaPlayer::playbackStateChanged, this,
            [this](QMediaPlayer::PlaybackState state) {
                m_isPlaying = (state == QMediaPlayer::PlayingState);
                emit playbackStateChanged(m_isPlaying);
            });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) { handleMediaStatusChanged(int(status)); });
    connect(m_player, &QMediaPlayer::metaDataChanged, this, &PlaybackController::handleMetaDataChanged);
    connect(m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &message) {
                const QString msg = QStringLiteral("播放失败：") + message;
                emit statusMessage(msg);
                emit errorOccurred(msg);
            });

    setupProviders();
}

void PlaybackController::setupProviders()
{
    auto *netease = new NeteaseProvider(m_nam, this);
    auto *qq = new QqProvider(m_nam, this);
    auto *kuwo = new KuwoProvider(m_nam, this);
    const QList<OnlineProvider *> all{netease, qq, kuwo};

    for (OnlineProvider *p : all) {
        m_providers.insert(p->key(), p);

        connect(p, &OnlineProvider::streamUrlReady, this,
                [this](const QString &songId, const QString &url) {
                    if (songId != m_pendingOnlineId || url.isEmpty())
                        return;
                    m_player->setSource(QUrl(url));
                    m_player->play();
                    emit statusMessage(QStringLiteral("正在播放在线曲目"));
                });

        connect(p, &OnlineProvider::streamUrlFailed, this,
                [this](const QString &songId, const QString &message) {
                    if (songId != m_pendingOnlineId)
                        return;
                    emit statusMessage(message);
                    emit errorOccurred(message);
                });

        connect(p, &OnlineProvider::lyricsReady, this,
                [this](const QString &songId, const QString &lrc) {
                    if (songId != m_pendingOnlineId)
                        return;
                    m_lyrics = parseLrc(lrc);
                    m_lyricHint = m_lyrics.isEmpty() ? QStringLiteral("暂无可显示的同步歌词") : QString();
                    emit lyricsChanged(m_lyrics, m_lyricHint);
                });

        connect(p, &OnlineProvider::lyricsFailed, this,
                [this](const QString &songId, const QString &message) {
                    if (songId != m_pendingOnlineId)
                        return;
                    m_lyrics.clear();
                    m_lyricHint = message;
                    emit lyricsChanged(m_lyrics, m_lyricHint);
                });
    }

    loadCookies();
    applyCookiesToProviders();
}

void PlaybackController::loadCookies()
{
    QSettings settings;
    m_cookies.clear();
    const QStringList keys{QStringLiteral("netease"), QStringLiteral("qq"), QStringLiteral("kuwo")};
    for (const QString &key : keys) {
        const QString val = settings.value(QStringLiteral("cookie/") + key).toString();
        if (!val.isEmpty())
            m_cookies.insert(key, val);
    }
}

void PlaybackController::applyCookiesToProviders()
{
    for (OnlineProvider *p : m_providers)
        p->setCookie(m_cookies.value(p->key()));
    emit loginStateChanged();
}

OnlineProvider *PlaybackController::provider(const QString &key) const
{
    return m_providers.value(key, nullptr);
}

QStringList PlaybackController::providerKeys() const
{
    return {QStringLiteral("netease"), QStringLiteral("qq"), QStringLiteral("kuwo")};
}

bool PlaybackController::isPlatformLoggedIn(const QString &key) const
{
    if (key == QLatin1String("kuwo"))
        return true;
    return !m_cookies.value(key).isEmpty();
}

void PlaybackController::loginOrManagePlatform(const QString &key, QWidget *parentWidget)
{
    if (key == QLatin1String("kuwo")) {
        emit statusMessage(QStringLiteral("酷我音乐公开接口免登录，直接搜索即可播放"));
        return;
    }
    if (m_webLogin) {
        emit statusMessage(QStringLiteral("登录窗口已经打开，请在浏览器中完成登录"));
        return;
    }

    if (!m_cookies.value(key).isEmpty()) {
        QMessageBox box(parentWidget);
        box.setWindowTitle(QStringLiteral("账号登录管理"));
        box.setText(key == QLatin1String("netease")
                        ? QStringLiteral("当前已登录网易云音乐。")
                        : QStringLiteral("当前已登录 QQ 音乐。"));
        QPushButton *relogin = box.addButton(QStringLiteral("重新登录"), QMessageBox::AcceptRole);
        QPushButton *logout = box.addButton(QStringLiteral("退出登录"), QMessageBox::DestructiveRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.exec();
        if (box.clickedButton() == logout) {
            logoutPlatform(key);
            return;
        }
        if (box.clickedButton() != relogin)
            return;
    }

    startWebLogin(key);
}

void PlaybackController::logoutPlatform(const QString &key)
{
    m_cookies.remove(key);
    QSettings settings;
    settings.remove(QStringLiteral("cookie/") + key);
    applyCookiesToProviders();
    emit statusMessage(QStringLiteral("已退出该平台登录"));
}

void PlaybackController::startWebLogin(const QString &key)
{
    m_webLogin = new WebLoginWindow(this);
    connect(m_webLogin, &WebLoginWindow::succeeded, this,
            [this](const QString &platform, const QString &cookie) {
                m_cookies.insert(platform, cookie);
                QSettings settings;
                settings.setValue(QStringLiteral("cookie/") + platform, cookie);
                applyCookiesToProviders();
                emit statusMessage(QStringLiteral("登录成功：")
                                   + (platform == QLatin1String("netease")
                                          ? QStringLiteral("网易云音乐")
                                          : QStringLiteral("QQ 音乐")));
                m_webLogin->deleteLater();
                m_webLogin = nullptr;
            });
    connect(m_webLogin, &WebLoginWindow::failed, this,
            [this](const QString &, const QString &message) {
                emit statusMessage(message);
                m_webLogin->deleteLater();
                m_webLogin = nullptr;
            });
    emit statusMessage(QStringLiteral("正在打开网页登录窗口，成功后会自动保存…"));
    m_webLogin->start(key);
}

Track PlaybackController::currentTrack() const
{
    if (m_queueIndex >= 0 && m_queueIndex < m_queue.size())
        return m_queue.at(m_queueIndex);
    return Track();
}

qint64 PlaybackController::position() const
{
    return m_demoMode ? m_demoPos : m_player->position();
}

qint64 PlaybackController::duration() const
{
    return m_demoMode ? m_demoDur : m_player->duration();
}

void PlaybackController::playTrackList(const QVector<Track> &tracks, int startIndex)
{
    if (tracks.isEmpty())
        return;
    m_demoMode = false;
    m_queue = tracks;
    m_queueIndex = qBound(0, startIndex, m_queue.size() - 1);
    emit queueChanged();
    startTrack(m_queue.at(m_queueIndex));
}

void PlaybackController::playSingle(const Track &track)
{
    if (!track.isValid())
        return;
    m_demoMode = false;

    for (int i = 0; i < m_queue.size(); ++i) {
        if (m_queue.at(i).id == track.id) {
            m_queueIndex = i;
            emit queueChanged();
            startTrack(m_queue.at(m_queueIndex));
            return;
        }
    }

    if (m_queueIndex >= 0 && m_queueIndex < m_queue.size()) {
        m_queue.insert(m_queueIndex + 1, track);
        ++m_queueIndex;
    } else {
        m_queue.append(track);
        m_queueIndex = m_queue.size() - 1;
    }
    emit queueChanged();
    startTrack(m_queue.at(m_queueIndex));
}

void PlaybackController::playQueueIndex(int index)
{
    if (index < 0 || index >= m_queue.size())
        return;
    m_demoMode = false;
    m_queueIndex = index;
    emit queueChanged();
    startTrack(m_queue.at(m_queueIndex));
}

void PlaybackController::enqueueNext(const Track &track)
{
    if (!track.isValid())
        return;
    if (m_queue.isEmpty()) {
        playSingle(track);
        return;
    }
    const int insertPos = qBound(0, m_queueIndex + 1, m_queue.size());
    m_queue.insert(insertPos, track);
    emit queueChanged();
    emit statusMessage(QStringLiteral("已加入下一首播放：") + track.title);
}

void PlaybackController::appendToQueue(const Track &track)
{
    if (!track.isValid())
        return;
    m_queue.append(track);
    if (m_queueIndex < 0)
        m_queueIndex = 0;
    emit queueChanged();
    emit statusMessage(QStringLiteral("已添加到播放队列：") + track.title);
}

void PlaybackController::removeFromQueue(int index)
{
    if (index < 0 || index >= m_queue.size())
        return;
    const bool removingCurrent = (index == m_queueIndex);
    m_queue.removeAt(index);
    if (m_queue.isEmpty()) {
        m_queueIndex = -1;
        stop();
        emit queueChanged();
        return;
    }
    if (index < m_queueIndex)
        --m_queueIndex;
    else if (removingCurrent) {
        if (m_queueIndex >= m_queue.size())
            m_queueIndex = 0;
        startTrack(m_queue.at(m_queueIndex));
    }
    emit queueChanged();
}

void PlaybackController::clearQueue()
{
    m_queue.clear();
    m_queueIndex = -1;
    m_pendingOnlineId.clear();
    m_lyrics.clear();
    m_lyricHint = QStringLiteral("选择一首歌曲开始聆听");
    m_player->stop();
    m_player->setSource(QUrl());
    emit queueChanged();
    emit currentTrackChanged(Track());
    emit lyricsChanged(m_lyrics, m_lyricHint);
}

void PlaybackController::startTrack(const Track &track)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (track.id == m_lastActivateId && now - m_lastActivateAt < 250)
        return;
    m_lastActivateId = track.id;
    m_lastActivateAt = now;

    m_player->stop();
    m_player->setSource(QUrl());
    m_lyrics.clear();
    m_lyricHint = QStringLiteral("正在加载歌词…");
    m_pendingOnlineId.clear();

    if (m_playlists)
        m_playlists->recordRecentPlay(track);

    emit currentTrackChanged(track);
    emit lyricsChanged(m_lyrics, m_lyricHint);
    emit positionChanged(0);
    emit durationChanged(track.durationMs);

    if (track.isLocal()) {
        const QImage cover = LocalMetadataReader::extractCoverImage(track.filePath);
        setCover(cover, track);
        loadLocalLyrics(track.filePath);

        m_player->setSource(QUrl::fromLocalFile(track.filePath));
        m_player->play();
        emit statusMessage(QStringLiteral("正在播放本地曲目：") + track.title);
    } else {
        setCover(QImage(), track);
        if (!track.coverUrl.isEmpty())
            fetchOnlineCover(track.id, track.coverUrl);

        OnlineProvider *p = m_providers.value(track.providerKey);
        if (!p) {
            emit statusMessage(QStringLiteral("未找到对应的在线音源"));
            return;
        }
        m_pendingOnlineId = track.onlineId;
        emit statusMessage(QStringLiteral("正在解析在线播放地址…"));
        const OnlineSong song = track.toOnlineSong();
        p->resolveStreamUrl(song);
        p->fetchLyrics(song);
    }
}

void PlaybackController::loadLocalLyrics(const QString &audioPath)
{
    const QString lrcPath = LocalMetadataReader::findLocalLyricFile(audioPath);
    if (lrcPath.isEmpty()) {
        m_lyrics.clear();
        m_lyricHint = QStringLiteral("未找到同名 .lrc 歌词，可点击下方按钮手动导入");
        emit lyricsChanged(m_lyrics, m_lyricHint);
        return;
    }

    const QString content = LocalMetadataReader::loadTextWithAutoEncoding(lrcPath);
    m_lyrics = parseLrc(content);
    m_lyricHint = m_lyrics.isEmpty() ? QStringLiteral("歌词文件为空或不包含时间戳") : QString();
    emit lyricsChanged(m_lyrics, m_lyricHint);
}

bool PlaybackController::loadExternalLyricFile(const QString &lrcPath)
{
    const QString content = LocalMetadataReader::loadTextWithAutoEncoding(lrcPath);
    if (content.trimmed().isEmpty())
        return false;
    m_lyrics = parseLrc(content);
    m_lyricHint = m_lyrics.isEmpty() ? QStringLiteral("未能解析出带时间戳的歌词行") : QString();
    emit lyricsChanged(m_lyrics, m_lyricHint);
    emit statusMessage(m_lyrics.isEmpty() ? m_lyricHint : QStringLiteral("已载入歌词文件"));
    return !m_lyrics.isEmpty();
}

void PlaybackController::setCover(const QImage &img, const Track &track)
{
    if (!img.isNull()) {
        m_currentCover = img;
        m_currentAccent = ThemeManager::extractAccentColor(img);
    } else {
        m_currentCover = ThemeManager::generateFallbackCover(track.title, track.displayArtist(), 512);
        m_currentAccent = ThemeManager::paletteAccentForSeed(track.title + track.artist);
    }
    emit currentCoverChanged(m_currentCover, m_currentAccent);
}

void PlaybackController::fetchOnlineCover(const QString &trackId, const QString &url)
{
    QNetworkRequest req((QUrl(url)));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout(10000);
    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, trackId]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError)
            return;
        const Track cur = currentTrack();
        if (cur.id != trackId)
            return;
        QImage img;
        if (img.loadFromData(reply->readAll())) {
            m_currentCover = img;
            m_currentAccent = ThemeManager::extractAccentColor(img);
            emit currentCoverChanged(m_currentCover, m_currentAccent);
        }
    });
}

void PlaybackController::handleMetaDataChanged()
{
    if (m_demoMode || m_queueIndex < 0 || m_queueIndex >= m_queue.size())
        return;
    const QMediaMetaData meta = m_player->metaData();
    const Track cur = m_queue.at(m_queueIndex);
    if (!cur.isLocal())
        return;

    // 只有当原文件解析未拿到封面时，才尝试用 QMediaPlayer 元数据里的封面图
    if (!cur.hasEmbeddedCover && cur.coverCachePath.isEmpty()) {
        QVariant coverVar = meta.value(QMediaMetaData::CoverArtImage);
        if (!coverVar.isValid())
            coverVar = meta.value(QMediaMetaData::ThumbnailImage);
        if (coverVar.canConvert<QImage>()) {
            const QImage img = coverVar.value<QImage>();
            if (!img.isNull())
                setCover(img, cur);
        }
    }
}

void PlaybackController::handleMediaStatusChanged(int status)
{
    if (m_demoMode)
        return;
    if (status == int(QMediaPlayer::EndOfMedia)) {
        const int nextIdx = chooseNextIndex(true);
        if (nextIdx >= 0) {
            m_queueIndex = nextIdx;
            emit queueChanged();
            startTrack(m_queue.at(m_queueIndex));
        }
    }
}

int PlaybackController::chooseNextIndex(bool fromAutoEnd) const
{
    if (m_queue.isEmpty())
        return -1;
    if (m_playMode == PlayMode::RepeatOne && fromAutoEnd)
        return m_queueIndex;
    if (m_playMode == PlayMode::Shuffle) {
        if (m_queue.size() == 1)
            return 0;
        int nextIdx = m_queueIndex;
        while (nextIdx == m_queueIndex)
            nextIdx = QRandomGenerator::global()->bounded(m_queue.size());
        return nextIdx;
    }
    if (m_queueIndex + 1 < m_queue.size())
        return m_queueIndex + 1;
    if (m_playMode == PlayMode::LoopAll || !fromAutoEnd)
        return 0;
    return -1;
}

void PlaybackController::togglePlayPause()
{
    if (m_demoMode) {
        m_isPlaying = !m_isPlaying;
        emit playbackStateChanged(m_isPlaying);
        return;
    }
    if (m_player->playbackState() == QMediaPlayer::PlayingState)
        m_player->pause();
    else if (m_player->source().isEmpty() && !m_queue.isEmpty())
        playQueueIndex(m_queueIndex >= 0 ? m_queueIndex : 0);
    else
        m_player->play();
}

void PlaybackController::play()
{
    if (m_player->source().isEmpty() && !m_queue.isEmpty())
        playQueueIndex(m_queueIndex >= 0 ? m_queueIndex : 0);
    else
        m_player->play();
}

void PlaybackController::pause()
{
    m_player->pause();
}

void PlaybackController::stop()
{
    m_player->stop();
}

void PlaybackController::next()
{
    if (m_queue.isEmpty())
        return;
    const int idx = chooseNextIndex(false);
    if (idx >= 0)
        playQueueIndex(idx);
}

void PlaybackController::previous()
{
    if (m_queue.isEmpty())
        return;
    if (position() > 4000) {
        seekTo(0);
        return;
    }
    if (m_playMode == PlayMode::Shuffle && m_queue.size() > 1) {
        int prevIdx = m_queueIndex;
        while (prevIdx == m_queueIndex)
            prevIdx = QRandomGenerator::global()->bounded(m_queue.size());
        playQueueIndex(prevIdx);
        return;
    }
    const int idx = (m_queueIndex > 0) ? (m_queueIndex - 1) : (m_queue.size() - 1);
    playQueueIndex(idx);
}

void PlaybackController::seekTo(qint64 ms)
{
    if (m_demoMode) {
        m_demoPos = qBound<qint64>(0, ms, m_demoDur);
        emit positionChanged(m_demoPos);
        return;
    }
    m_player->setPosition(std::max<qint64>(0, ms));
}

void PlaybackController::seekRelative(qint64 deltaMs)
{
    const qint64 dur = duration();
    if (dur <= 0)
        return;
    seekTo(qBound<qint64>(0, position() + deltaMs, dur));
}

void PlaybackController::setVolume(int percent)
{
    m_volumePercent = qBound(0, percent, 100);
    if (m_volumePercent > 0)
        m_muted = false;
    m_audio->setMuted(m_muted);
    m_audio->setVolume(m_volumePercent / 100.0);
    QSettings settings;
    settings.setValue(QStringLiteral("player/volume"), m_volumePercent);
    emit volumeChanged(m_volumePercent, m_muted);
}

void PlaybackController::toggleMute()
{
    m_muted = !m_muted;
    m_audio->setMuted(m_muted);
    emit volumeChanged(m_volumePercent, m_muted);
}

void PlaybackController::setPlayMode(PlayMode mode)
{
    if (m_playMode == mode)
        return;
    m_playMode = mode;
    QSettings settings;
    settings.setValue(QStringLiteral("player/mode"), int(mode));
    emit playModeChanged(mode);
}

void PlaybackController::cyclePlayMode()
{
    switch (m_playMode) {
    case PlayMode::LoopAll: setPlayMode(PlayMode::Shuffle); break;
    case PlayMode::Shuffle: setPlayMode(PlayMode::RepeatOne); break;
    case PlayMode::RepeatOne: setPlayMode(PlayMode::Sequential); break;
    case PlayMode::Sequential: setPlayMode(PlayMode::LoopAll); break;
    }
}

void PlaybackController::setDemoState(const Track &track,
                                      const QImage &cover,
                                      const QColor &accent,
                                      const QVector<LyricLine> &lyrics,
                                      qint64 positionMs,
                                      qint64 durationMs)
{
    m_demoMode = true;
    m_queue = {track};
    m_queueIndex = 0;
    m_currentCover = cover;
    m_currentAccent = accent;
    m_lyrics = lyrics;
    m_lyricHint.clear();
    m_demoPos = positionMs;
    m_demoDur = durationMs;
    m_isPlaying = true;
    emit queueChanged();
    emit currentTrackChanged(track);
    emit currentCoverChanged(m_currentCover, m_currentAccent);
    emit lyricsChanged(m_lyrics, m_lyricHint);
    emit durationChanged(m_demoDur);
    emit positionChanged(m_demoPos);
    emit playbackStateChanged(true);
}
