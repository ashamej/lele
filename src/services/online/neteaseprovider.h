#pragma once

#include "onlineprovider.h"

class NeteaseProvider : public OnlineProvider
{
    Q_OBJECT

public:
    explicit NeteaseProvider(QNetworkAccessManager *nam, QObject *parent = nullptr)
        : OnlineProvider(nam, parent) {}

    QString key() const override { return QStringLiteral("netease"); }
    QString displayName() const override { return QStringLiteral("网易云音乐"); }

    void search(const QString &keyword, int limit = 20) override;
    void resolveStreamUrl(const OnlineSong &song) override;
    void fetchLyrics(const OnlineSong &song) override;

private:
    // 不需要登录的公开播放地址（song/media/outer/url），会员取流失败时兜底用。
    void resolvePublic(const OnlineSong &song);
};
