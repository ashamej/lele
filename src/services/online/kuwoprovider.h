#pragma once

#include "onlineprovider.h"

class KuwoProvider : public OnlineProvider
{
    Q_OBJECT

public:
    explicit KuwoProvider(QNetworkAccessManager *nam, QObject *parent = nullptr)
        : OnlineProvider(nam, parent) {}

    QString key() const override { return QStringLiteral("kuwo"); }
    QString displayName() const override { return QStringLiteral("酷我音乐"); }

    void search(const QString &keyword, int limit = 20) override;
    void resolveStreamUrl(const OnlineSong &song) override;
    void fetchLyrics(const OnlineSong &song) override;

private:
    static QList<OnlineSong> parseSearch(const QString &raw);
};
