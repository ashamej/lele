#pragma once

#include <QString>
#include <QFileInfo>

namespace FormatUtils {

inline QString formatDurationMs(qint64 ms)
{
    if (ms < 0)
        ms = 0;
    const qint64 totalSeconds = ms / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

inline QString formatDurationSec(int sec)
{
    return formatDurationMs(qint64(sec) * 1000);
}

inline QString formatTotalDuration(qint64 totalSec)
{
    if (totalSec <= 0)
        return QStringLiteral("0 分钟");
    const qint64 hours = totalSec / 3600;
    const qint64 minutes = (totalSec % 3600) / 60;
    if (hours > 0) {
        if (minutes > 0)
            return QStringLiteral("%1 小时 %2 分钟").arg(hours).arg(minutes);
        return QStringLiteral("%1 小时").arg(hours);
    }
    if (minutes > 0)
        return QStringLiteral("%1 分钟").arg(minutes);
    return QStringLiteral("%1 秒").arg(totalSec);
}

inline QString formatFileSize(qint64 bytes)
{
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QStringLiteral("%1 KB").arg(double(bytes) / 1024.0, 0, 'f', 1);
    return QStringLiteral("%1 MB").arg(double(bytes) / (1024.0 * 1024.0), 0, 'f', 1);
}

inline QString fileExtensionUpper(const QString &filePath)
{
    return QFileInfo(filePath).suffix().toUpper();
}

} // namespace FormatUtils
