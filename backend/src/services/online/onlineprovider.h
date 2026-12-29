#pragma once

#include <QObject>
#include <QList>
#include <QString>
#include <QNetworkAccessManager>

#include "onlinesong.h"

// 一个平台就是一个 provider，实现三件事：搜索、拿播放地址、拿歌词。
// 网络请求统一走传入的 QNetworkAccessManager，回调通过信号抛给界面。
class OnlineProvider : public QObject
{
    Q_OBJECT

public:
    explicit OnlineProvider(QNetworkAccessManager *nam, QObject *parent = nullptr)
        : QObject(parent), m_nam(nam) {}

    ~OnlineProvider() override = default;

    virtual QString key() const = 0;         // 内部标识：netease / qq / kuwo
    virtual QString displayName() const = 0; // 界面显示的名字

    virtual void search(const QString &keyword, int limit = 20) = 0;
    virtual void resolveStreamUrl(const OnlineSong &song) = 0;
    virtual void fetchLyrics(const OnlineSong &song) = 0;

    // 登录后把浏览器里的 Cookie 交进来，请求会带上它，会员歌才能取到播放地址。
    void setCookie(const QString &cookie) { m_cookie = cookie.trimmed(); }
    QString cookie() const { return m_cookie; }

signals:
    void searchFinished(const QList<OnlineSong> &songs);
    void searchFailed(const QString &message);

    void streamUrlReady(const QString &songId, const QString &url);
    void streamUrlFailed(const QString &songId, const QString &message);

    void lyricsReady(const QString &songId, const QString &lrc);
    void lyricsFailed(const QString &songId, const QString &message);

protected:
    // 几个平台的文本里会混 html 实体，统一在这里还原一下。
    static QString cleanText(QString text);

    QNetworkAccessManager *m_nam;
    QString m_cookie;
};
