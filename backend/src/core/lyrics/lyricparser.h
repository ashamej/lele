#pragma once

#include <QString>
#include <QVector>

struct LyricLine
{
    int timeMs = 0;
    QString text;
};

// 解析标准 LRC：一行一个 [mm:ss.xx] 时间戳，可能有多条时间戳共用一行歌词。
// 同时处理 [offset:±ms] 全局偏移。
QVector<LyricLine> parseLrc(const QString &text);
