#pragma once

#include <QImage>
#include <QString>

#include "track.h"

namespace LocalMetadataReader {

// 读取本地音频文件元数据（标题、歌手、专辑、时长、是否有内嵌/目录封面）。
Track readTrackMetadata(const QString &filePath);

// 提取本地音频文件专辑封面（内嵌标签优先，其次同目录封面图）。
QImage extractCoverImage(const QString &filePath);

// 查找同目录同名或唯一候选封面图。
QString findSidecarCoverPath(const QString &audioFilePath);

// 查找同目录同名 .lrc 歌词文件。
QString findLocalLyricFile(const QString &audioFilePath);

// 以 UTF-8（严格校验）优先，失败则回退系统本地编码（兼容 GBK/GB18030）读取文本。
QString loadTextWithAutoEncoding(const QString &filePath);

// 判断文件扩展名是否为受支持的音频格式。
bool isSupportedAudioFile(const QString &filePath);

// 返回支持的音频后缀列表（用于文件对话框筛选与目录扫描）。
QStringList supportedAudioExtensions();

} // namespace LocalMetadataReader
