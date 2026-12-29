#include "localmetadatareader.h"

#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringDecoder>
#include <QStringList>
#include <QtEndian>
#include <algorithm>
#include <cstring>

namespace {

constexpr qint64 kMaxTagReadBytes = 20 * 1024 * 1024; // 20 MB upper bound for cover/metadata safety

quint32 readBE24(const uchar *p)
{
    return (quint32(p[0]) << 16) | (quint32(p[1]) << 8) | quint32(p[2]);
}

quint32 readBE32(const uchar *p)
{
    return (quint32(p[0]) << 24) | (quint32(p[1]) << 16) | (quint32(p[2]) << 8) | quint32(p[3]);
}

quint64 readBE64(const uchar *p)
{
    return (quint64(readBE32(p)) << 32) | quint64(readBE32(p + 4));
}

quint32 readLE32(const uchar *p)
{
    return quint32(p[0]) | (quint32(p[1]) << 8) | (quint32(p[2]) << 16) | (quint32(p[3]) << 24);
}

quint32 readSynchsafe32(const uchar *p)
{
    return ((quint32(p[0]) & 0x7F) << 21)
         | ((quint32(p[1]) & 0x7F) << 14)
         | ((quint32(p[2]) & 0x7F) << 7)
         | (quint32(p[3]) & 0x7F);
}

bool isSynchsafe(const uchar *p)
{
    return (p[0] & 0x80) == 0 && (p[1] & 0x80) == 0 && (p[2] & 0x80) == 0 && (p[3] & 0x80) == 0;
}

QByteArray removeUnsynchronisation(const QByteArray &in)
{
    QByteArray out;
    out.reserve(in.size());
    for (int i = 0; i < in.size(); ++i) {
        const uchar c = uchar(in.at(i));
        out.append(char(c));
        if (c == 0xFF && i + 1 < in.size() && uchar(in.at(i + 1)) == 0x00)
            ++i;
    }
    return out;
}

QString decodeId3String(uchar encoding, const QByteArray &raw)
{
    QByteArray data = raw;
    if (encoding == 0) {
        // ISO-8859-1 (有时中文老标签实际是 GBK，优先尝试 UTF-8 否则 Latin1/System)
        const int nullPos = data.indexOf('\0');
        if (nullPos >= 0)
            data.truncate(nullPos);
        QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
        QString decoded = utf8.decode(data);
        if (!utf8.hasError())
            return decoded.trimmed();
        QStringDecoder local(QStringDecoder::System);
        return QString(local.decode(data)).trimmed();
    }
    if (encoding == 1) {
        // UTF-16 with BOM
        if (data.size() < 2)
            return QString();
        const uchar b0 = uchar(data.at(0));
        const uchar b1 = uchar(data.at(1));
        QStringDecoder::Encoding enc = QStringDecoder::Utf16LE;
        int start = 0;
        if (b0 == 0xFF && b1 == 0xFE) {
            enc = QStringDecoder::Utf16LE;
            start = 2;
        } else if (b0 == 0xFE && b1 == 0xFF) {
            enc = QStringDecoder::Utf16BE;
            start = 2;
        }
        int end = data.size();
        for (int i = start; i + 1 < data.size(); i += 2) {
            if (data.at(i) == '\0' && data.at(i + 1) == '\0') {
                end = i;
                break;
            }
        }
        QStringDecoder dec(enc);
        return QString(dec.decode(data.mid(start, end - start))).trimmed();
    }
    if (encoding == 2) {
        // UTF-16BE without BOM
        int end = data.size();
        for (int i = 0; i + 1 < data.size(); i += 2) {
            if (data.at(i) == '\0' && data.at(i + 1) == '\0') {
                end = i;
                break;
            }
        }
        QStringDecoder dec(QStringDecoder::Utf16BE);
        return QString(dec.decode(data.mid(0, end))).trimmed();
    }
    if (encoding == 3) {
        const int nullPos = data.indexOf('\0');
        if (nullPos >= 0)
            data.truncate(nullPos);
        return QString::fromUtf8(data).trimmed();
    }
    return QString::fromUtf8(data).trimmed();
}

int findStringEnd(uchar encoding, const QByteArray &data, int start)
{
    if (encoding == 1 || encoding == 2) {
        for (int i = start; i + 1 < data.size(); i += 2) {
            if (data.at(i) == '\0' && data.at(i + 1) == '\0')
                return i + 2;
        }
        return data.size();
    }
    const int pos = data.indexOf('\0', start);
    return pos >= 0 ? (pos + 1) : data.size();
}

QImage decodeImageBytes(const QByteArray &bytes)
{
    if (bytes.size() < 16)
        return QImage();
    QImage img;
    if (img.loadFromData(bytes))
        return img;
    return QImage();
}

struct ParsedTags
{
    QString title;
    QString artist;
    QString album;
    int durationMs = 0;
    QImage cover;
    bool hasCover = false;
};

void parseId3v2(QFile &file, ParsedTags &tags, bool wantCover)
{
    file.seek(0);
    const QByteArray header = file.read(10);
    if (header.size() < 10 || header.left(3) != "ID3")
        return;

    const uchar version = uchar(header.at(3));
    if (version < 2 || version > 4)
        return;
    const uchar flags = uchar(header.at(5));
    const quint32 tagSize = readSynchsafe32(reinterpret_cast<const uchar *>(header.constData() + 6));
    if (tagSize == 0)
        return;

    const qint64 readLen = std::min<qint64>(tagSize, kMaxTagReadBytes);
    QByteArray body = file.read(readLen);
    if (body.isEmpty())
        return;

    const bool globalUnsync = (flags & 0x80) != 0;
    if (globalUnsync && version < 4)
        body = removeUnsynchronisation(body);

    int pos = 0;
    // Skip extended header (v2.3 / v2.4)
    if ((flags & 0x40) != 0 && version >= 3 && pos + 4 <= body.size()) {
        const uchar *ep = reinterpret_cast<const uchar *>(body.constData() + pos);
        const quint32 extSize = (version == 4) ? readSynchsafe32(ep) : (readBE32(ep) + 4);
        if (extSize > 0 && pos + int(extSize) <= body.size())
            pos += int(extSize);
    }

    while (pos < body.size()) {
        QByteArray frameId;
        quint32 frameSize = 0;
        quint16 frameFlags = 0;
        int headerSize = 0;

        if (version == 2) {
            if (pos + 6 > body.size())
                break;
            frameId = body.mid(pos, 3);
            if (frameId.at(0) == '\0')
                break;
            frameSize = readBE24(reinterpret_cast<const uchar *>(body.constData() + pos + 3));
            headerSize = 6;
        } else {
            if (pos + 10 > body.size())
                break;
            frameId = body.mid(pos, 4);
            if (frameId.at(0) == '\0')
                break;
            const uchar *sp = reinterpret_cast<const uchar *>(body.constData() + pos + 4);
            if (version == 4 && isSynchsafe(sp))
                frameSize = readSynchsafe32(sp);
            else
                frameSize = readBE32(sp);
            frameFlags = (quint16(uchar(body.at(pos + 8))) << 8) | quint16(uchar(body.at(pos + 9)));
            headerSize = 10;
        }

        if (frameSize == 0 || pos + headerSize + qint64(frameSize) > body.size())
            break;

        QByteArray frameData = body.mid(pos + headerSize, int(frameSize));
        pos += headerSize + int(frameSize);

        // ID3v2.4 per-frame unsynchronisation / data length indicator
        if (version == 4) {
            int dataOffset = 0;
            if ((frameFlags & 0x0001) != 0 && frameData.size() >= 4)
                dataOffset = 4;
            if (dataOffset > 0)
                frameData = frameData.mid(dataOffset);
            if ((frameFlags & 0x0002) != 0)
                frameData = removeUnsynchronisation(frameData);
        }

        if (frameId == "TIT2" || frameId == "TT2") {
            if (!frameData.isEmpty() && tags.title.isEmpty())
                tags.title = decodeId3String(uchar(frameData.at(0)), frameData.mid(1));
        } else if (frameId == "TPE1" || frameId == "TP1") {
            if (!frameData.isEmpty() && tags.artist.isEmpty())
                tags.artist = decodeId3String(uchar(frameData.at(0)), frameData.mid(1));
        } else if (frameId == "TALB" || frameId == "TAL") {
            if (!frameData.isEmpty() && tags.album.isEmpty())
                tags.album = decodeId3String(uchar(frameData.at(0)), frameData.mid(1));
        } else if (frameId == "TLEN") {
            if (!frameData.isEmpty() && tags.durationMs <= 0) {
                const QString msStr = decodeId3String(uchar(frameData.at(0)), frameData.mid(1));
                bool ok = false;
                const int ms = msStr.toInt(&ok);
                if (ok && ms > 0)
                    tags.durationMs = ms;
            }
        } else if (frameId == "APIC" || frameId == "PIC") {
            tags.hasCover = true;
            if (wantCover && tags.cover.isNull() && frameData.size() > 6) {
                const uchar encoding = uchar(frameData.at(0));
                int imgOffset = -1;
                if (frameId == "APIC") {
                    const int mimeEnd = frameData.indexOf('\0', 1);
                    if (mimeEnd > 0 && mimeEnd + 2 < frameData.size()) {
                        // skip mime+'\0' and picture type byte (1 byte)
                        imgOffset = findStringEnd(encoding, frameData, mimeEnd + 2);
                    }
                } else {
                    // ID3v2.2 PIC: encoding(1) + imageFormat(3) + picType(1) + description
                    if (frameData.size() > 6)
                        imgOffset = findStringEnd(encoding, frameData, 5);
                }
                if (imgOffset > 0 && imgOffset < frameData.size()) {
                    const QImage img = decodeImageBytes(frameData.mid(imgOffset));
                    if (!img.isNull())
                        tags.cover = img;
                }
            }
        }
    }
}

void parseFlac(QFile &file, ParsedTags &tags, bool wantCover)
{
    file.seek(0);
    if (file.read(4) != "fLaC")
        return;

    while (!file.atEnd()) {
        const QByteArray blockHeader = file.read(4);
        if (blockHeader.size() < 4)
            break;
        const uchar b0 = uchar(blockHeader.at(0));
        const bool isLast = (b0 & 0x80) != 0;
        const uchar type = (b0 & 0x7F);
        const quint32 blockLen = readBE24(reinterpret_cast<const uchar *>(blockHeader.constData() + 1));

        if (blockLen > kMaxTagReadBytes) {
            file.seek(file.pos() + blockLen);
            if (isLast)
                break;
            continue;
        }

        if (type == 0 && blockLen >= 18) {
            // STREAMINFO
            const QByteArray data = file.read(blockLen);
            if (data.size() >= 18) {
                const uchar *p = reinterpret_cast<const uchar *>(data.constData() + 10);
                const quint32 sampleRate = (quint32(p[0]) << 12) | (quint32(p[1]) << 4) | (quint32(p[2]) >> 4);
                const quint64 totalSamples = (quint64(p[3] & 0x0F) << 32)
                                           | (quint64(p[4]) << 24)
                                           | (quint64(p[5]) << 16)
                                           | (quint64(p[6]) << 8)
                                           | quint64(p[7]);
                if (sampleRate > 0 && totalSamples > 0)
                    tags.durationMs = int((totalSamples * 1000ULL) / sampleRate);
            }
        } else if (type == 4 && blockLen >= 8) {
            // VORBIS_COMMENT
            const QByteArray data = file.read(blockLen);
            if (data.size() >= 8) {
                const uchar *p = reinterpret_cast<const uchar *>(data.constData());
                const quint32 vendorLen = readLE32(p);
                qint64 off = 4 + qint64(vendorLen);
                if (off + 4 <= data.size()) {
                    const quint32 count = readLE32(p + off);
                    off += 4;
                    for (quint32 i = 0; i < count && off + 4 <= data.size(); ++i) {
                        const quint32 entryLen = readLE32(p + off);
                        off += 4;
                        if (off + qint64(entryLen) > data.size())
                            break;
                        const QString entry = QString::fromUtf8(data.mid(int(off), int(entryLen)));
                        off += qint64(entryLen);
                        const int eq = entry.indexOf(QLatin1Char('='));
                        if (eq <= 0)
                            continue;
                        const QString key = entry.left(eq).toUpper();
                        const QString val = entry.mid(eq + 1).trimmed();
                        if (key == QLatin1String("TITLE") && tags.title.isEmpty())
                            tags.title = val;
                        else if (key == QLatin1String("ARTIST") && tags.artist.isEmpty())
                            tags.artist = val;
                        else if (key == QLatin1String("ALBUM") && tags.album.isEmpty())
                            tags.album = val;
                    }
                }
            }
        } else if (type == 6 && blockLen >= 32) {
            // PICTURE
            tags.hasCover = true;
            if (wantCover && tags.cover.isNull()) {
                const QByteArray data = file.read(blockLen);
                if (data.size() >= 32) {
                    const uchar *p = reinterpret_cast<const uchar *>(data.constData());
                    qint64 off = 4; // picture type
                    const quint32 mimeLen = readBE32(p + off);
                    off += 4 + qint64(mimeLen);
                    if (off + 4 <= data.size()) {
                        const quint32 descLen = readBE32(p + off);
                        off += 4 + qint64(descLen) + 16; // skip width/height/depth/colors
                        if (off + 4 <= data.size()) {
                            const quint32 imgLen = readBE32(p + off);
                            off += 4;
                            if (imgLen > 0 && off + qint64(imgLen) <= data.size()) {
                                const QImage img = decodeImageBytes(data.mid(int(off), int(imgLen)));
                                if (!img.isNull())
                                    tags.cover = img;
                            }
                        }
                    }
                }
            } else {
                file.seek(file.pos() + blockLen);
            }
        } else {
            file.seek(file.pos() + blockLen);
        }

        if (isLast)
            break;
    }
}

void parseMp4Atoms(QFile &file, qint64 start, qint64 end, ParsedTags &tags, bool wantCover, int depth)
{
    if (depth > 8 || start >= end)
        return;

    qint64 pos = start;
    while (pos + 8 <= end) {
        file.seek(pos);
        const QByteArray hdr = file.read(8);
        if (hdr.size() < 8)
            break;
        quint64 size = readBE32(reinterpret_cast<const uchar *>(hdr.constData()));
        const QByteArray type = hdr.mid(4, 4);
        qint64 headerSize = 8;

        if (size == 1) {
            const QByteArray ext = file.read(8);
            if (ext.size() < 8)
                break;
            size = readBE64(reinterpret_cast<const uchar *>(ext.constData()));
            headerSize = 16;
        } else if (size == 0) {
            size = quint64(end - pos);
        }

        if (size < quint64(headerSize) || pos + qint64(size) > end)
            break;

        const qint64 bodyStart = pos + headerSize;
        const qint64 bodyEnd = pos + qint64(size);
        const qint64 bodySize = bodyEnd - bodyStart;

        if (type == "moov" || type == "udta" || type == "ilst") {
            parseMp4Atoms(file, bodyStart, bodyEnd, tags, wantCover, depth + 1);
        } else if (type == "meta") {
            // meta box has 4-byte version/flags before children
            if (bodySize > 4)
                parseMp4Atoms(file, bodyStart + 4, bodyEnd, tags, wantCover, depth + 1);
        } else if (type == "mvhd" && bodySize >= 20 && tags.durationMs <= 0) {
            const QByteArray data = file.read(std::min<qint64>(bodySize, 40));
            if (data.size() >= 20) {
                const uchar ver = uchar(data.at(0));
                if (ver == 0 && data.size() >= 20) {
                    const quint32 scale = readBE32(reinterpret_cast<const uchar *>(data.constData() + 12));
                    const quint32 dur = readBE32(reinterpret_cast<const uchar *>(data.constData() + 16));
                    if (scale > 0 && dur > 0)
                        tags.durationMs = int((quint64(dur) * 1000ULL) / scale);
                } else if (ver == 1 && data.size() >= 32) {
                    const quint32 scale = readBE32(reinterpret_cast<const uchar *>(data.constData() + 20));
                    const quint64 dur = readBE64(reinterpret_cast<const uchar *>(data.constData() + 24));
                    if (scale > 0 && dur > 0)
                        tags.durationMs = int((dur * 1000ULL) / scale);
                }
            }
        } else if ((type == QByteArray::fromHex("a96e616d")      // ©nam
                    || type == QByteArray::fromHex("a9415254")   // ©ART
                    || type == QByteArray::fromHex("a9616c62")   // ©alb
                    || type == "covr")
                   && bodySize > 16 && bodySize <= kMaxTagReadBytes) {
            const QByteArray box = file.read(bodySize);
            if (box.size() > 16) {
                const quint32 dataSize = readBE32(reinterpret_cast<const uchar *>(box.constData()));
                const QByteArray dataTag = box.mid(4, 4);
                if (dataTag == "data" && dataSize >= 16 && qint64(dataSize) <= box.size()) {
                    const QByteArray payload = box.mid(16, int(dataSize) - 16);
                    if (type == QByteArray::fromHex("a96e616d") && tags.title.isEmpty())
                        tags.title = QString::fromUtf8(payload).trimmed();
                    else if (type == QByteArray::fromHex("a9415254") && tags.artist.isEmpty())
                        tags.artist = QString::fromUtf8(payload).trimmed();
                    else if (type == QByteArray::fromHex("a9616c62") && tags.album.isEmpty())
                        tags.album = QString::fromUtf8(payload).trimmed();
                    else if (type == "covr") {
                        tags.hasCover = true;
                        if (wantCover && tags.cover.isNull()) {
                            const QImage img = decodeImageBytes(payload);
                            if (!img.isNull())
                                tags.cover = img;
                        }
                    }
                }
            }
        }

        pos = bodyEnd;
    }
}

void fallbackFromFilename(const QFileInfo &info, ParsedTags &tags)
{
    if (!tags.title.isEmpty())
        return;
    const QString base = info.completeBaseName().trimmed();
    const int sep = base.indexOf(QStringLiteral(" - "));
    if (sep > 0) {
        if (tags.artist.isEmpty())
            tags.artist = base.left(sep).trimmed();
        tags.title = base.mid(sep + 3).trimmed();
    } else {
        tags.title = base;
    }
}

ParsedTags parseFile(const QString &filePath, bool wantCover)
{
    ParsedTags tags;
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile())
        return tags;

    QFile file(filePath);
    if (file.open(QIODevice::ReadOnly)) {
        const QString ext = info.suffix().toLower();
        const QByteArray magic = file.read(12);
        file.seek(0);

        if (magic.startsWith("ID3"))
            parseId3v2(file, tags, wantCover);
        else if (magic.startsWith("fLaC"))
            parseFlac(file, tags, wantCover);
        else if (ext == QLatin1String("m4a") || ext == QLatin1String("mp4")
                 || ext == QLatin1String("aac") || magic.mid(4, 4) == "ftyp")
            parseMp4Atoms(file, 0, file.size(), tags, wantCover, 0);
        file.close();
    }

    fallbackFromFilename(info, tags);
    return tags;
}

} // namespace

namespace LocalMetadataReader {

QStringList supportedAudioExtensions()
{
    return {
        QStringLiteral("mp3"),
        QStringLiteral("flac"),
        QStringLiteral("wav"),
        QStringLiteral("m4a"),
        QStringLiteral("aac"),
        QStringLiteral("ogg"),
        QStringLiteral("opus"),
        QStringLiteral("wma")
    };
}

bool isSupportedAudioFile(const QString &filePath)
{
    const QString ext = QFileInfo(filePath).suffix().toLower();
    return supportedAudioExtensions().contains(ext);
}

QString findSidecarCoverPath(const QString &audioFilePath)
{
    const QFileInfo info(audioFilePath);
    const QDir dir = info.dir();
    const QString base = info.completeBaseName();
    const QStringList imgExts{QStringLiteral("jpg"), QStringLiteral("jpeg"),
                              QStringLiteral("png"), QStringLiteral("webp")};

    for (const QString &ext : imgExts) {
        const QString sameName = dir.filePath(base + QLatin1Char('.') + ext);
        if (QFileInfo::exists(sameName))
            return sameName;
    }

    const QStringList commonNames{QStringLiteral("cover"), QStringLiteral("folder"),
                                  QStringLiteral("front"), QStringLiteral("album")};
    for (const QString &name : commonNames) {
        for (const QString &ext : imgExts) {
            const QString candidate = dir.filePath(name + QLatin1Char('.') + ext);
            if (QFileInfo::exists(candidate))
                return candidate;
        }
    }
    return QString();
}

QString findLocalLyricFile(const QString &audioFilePath)
{
    const QFileInfo info(audioFilePath);
    const QDir dir = info.dir();
    const QString exact = dir.filePath(info.completeBaseName() + QStringLiteral(".lrc"));
    if (QFileInfo::exists(exact))
        return exact;
    const QString upper = dir.filePath(info.completeBaseName() + QStringLiteral(".LRC"));
    if (QFileInfo::exists(upper))
        return upper;
    return QString();
}

QString loadTextWithAutoEncoding(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    QByteArray raw = file.readAll();
    file.close();
    if (raw.isEmpty())
        return QString();

    // Check UTF-16 BOM
    if (raw.size() >= 2) {
        if (uchar(raw.at(0)) == 0xFF && uchar(raw.at(1)) == 0xFE) {
            QStringDecoder dec(QStringDecoder::Utf16LE);
            return dec.decode(raw.mid(2));
        }
        if (uchar(raw.at(0)) == 0xFE && uchar(raw.at(1)) == 0xFF) {
            QStringDecoder dec(QStringDecoder::Utf16BE);
            return dec.decode(raw.mid(2));
        }
    }
    // Strip UTF-8 BOM
    if (raw.startsWith("\xEF\xBB\xBF"))
        raw = raw.mid(3);

    QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    const QString utf8Text = utf8.decode(raw);
    if (!utf8.hasError())
        return utf8Text;

    QStringDecoder sys(QStringDecoder::System);
    return sys.decode(raw);
}

Track readTrackMetadata(const QString &filePath)
{
    const QFileInfo info(filePath);
    const QString canonical = info.canonicalFilePath().isEmpty()
                                  ? QDir::cleanPath(info.absoluteFilePath())
                                  : info.canonicalFilePath();

    const ParsedTags tags = parseFile(canonical, false);

    Track track;
    track.sourceType = Track::SourceType::Local;
    track.id = QStringLiteral("local:") + canonical;
    track.filePath = canonical;
    track.title = tags.title.isEmpty() ? info.completeBaseName() : tags.title;
    track.artist = tags.artist;
    track.album = tags.album;
    track.durationMs = tags.durationMs;
    track.hasEmbeddedCover = tags.hasCover;
    track.coverCachePath = findSidecarCoverPath(canonical);
    track.addedAt = QDateTime::currentMSecsSinceEpoch();
    return track;
}

QImage extractCoverImage(const QString &filePath)
{
    const ParsedTags tags = parseFile(filePath, true);
    if (!tags.cover.isNull())
        return tags.cover;

    const QString sidecar = findSidecarCoverPath(filePath);
    if (!sidecar.isEmpty()) {
        QImage img(sidecar);
        if (!img.isNull())
            return img;
    }
    return QImage();
}

} // namespace LocalMetadataReader
