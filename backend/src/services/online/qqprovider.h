#pragma once

#include "onlineprovider.h"

class QqProvider : public OnlineProvider
{
    Q_OBJECT

public:
    explicit QqProvider(QNetworkAccessManager *nam, QObject *parent = nullptr)
        : OnlineProvider(nam, parent) {}

    QString key() const override { return QStringLiteral("qq"); }
    QString displayName() const override { return QStringLiteral("QQ 音乐"); }

    void search(const QString &keyword, int limit = 20) override;
    void resolveStreamUrl(const OnlineSong &song) override;
    void fetchLyrics(const OnlineSong &song) override;
};
