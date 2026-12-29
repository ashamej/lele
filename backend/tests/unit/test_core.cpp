#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QtEndian>
#include <cstdio>

#include "core/lyrics/lyricparser.h"
#include "core/playlist/playlistmanager.h"
#include "data/metadata/localmetadatareader.h"
#include "data/metadata/track.h"
#include "utils/formatutils.h"

namespace {

int g_failed = 0;

void expect(bool cond, const char *name)
{
    if (!cond) {
        std::fprintf(stderr, "[FAIL] %s\n", name);
        ++g_failed;
    } else {
        std::printf("[PASS] %s\n", name);
    }
}

void writeSynchsafe(QByteArray &out, quint32 val)
{
    out.append(char((val >> 21) & 0x7F));
    out.append(char((val >> 14) & 0x7F));
    out.append(char((val >> 7) & 0x7F));
    out.append(char(val & 0x7F));
}

void writeBE32(QByteArray &out, quint32 val)
{
    out.append(char((val >> 24) & 0xFF));
    out.append(char((val >> 16) & 0xFF));
    out.append(char((val >> 8) & 0xFF));
    out.append(char(val & 0xFF));
}

QByteArray makeTestPngBytes()
{
    QImage img(64, 64, QImage::Format_ARGB32);
    img.fill(QColor(250, 45, 72));
    QByteArray png;
    QBuffer buf(&png);
    buf.open(QIODevice::WriteOnly);
    img.save(&buf, "PNG");
    return png;
}

QByteArray makeId3v23Mp3(const QString &title, const QString &artist, const QByteArray &png)
{
    auto addTextFrame = [](QByteArray &body, const char id[4], const QString &text) {
        QByteArray payload;
        payload.append(char(3)); // UTF-8
        payload.append(text.toUtf8());
        body.append(id, 4);
        writeBE32(body, quint32(payload.size()));
        body.append('\0');
        body.append('\0');
        body.append(payload);
    };

    QByteArray body;
    addTextFrame(body, "TIT2", title);
    addTextFrame(body, "TPE1", artist);
    addTextFrame(body, "TALB", QStringLiteral("Test Album"));

    QByteArray apic;
    apic.append(char(0)); // ISO-8859-1 description
    apic.append("image/png");
    apic.append('\0');
    apic.append(char(3)); // front cover
    apic.append('\0');    // empty description
    apic.append(png);

    body.append("APIC", 4);
    writeBE32(body, quint32(apic.size()));
    body.append('\0');
    body.append('\0');
    body.append(apic);

    QByteArray out;
    out.append("ID3", 3);
    out.append(char(3)); // v2.3
    out.append(char(0));
    out.append(char(0));
    writeSynchsafe(out, quint32(body.size()));
    out.append(body);
    out.append(QByteArray(128, '\xFF'));
    return out;
}

QByteArray makeFlacWithPicture(const QString &title, const QByteArray &png)
{
    QByteArray out;
    out.append("fLaC", 4);

    // STREAMINFO (18 bytes minimal)
    QByteArray streamInfo(34, '\0');
    // sample rate = 44100 (0xAC44), total samples = 44100 * 10
    streamInfo[10] = char(0x0A);
    streamInfo[11] = char(0xC4);
    streamInfo[12] = char(0x40);
    const quint64 samples = 441000ULL;
    streamInfo[13] = char((samples >> 32) & 0x0F);
    streamInfo[14] = char((samples >> 24) & 0xFF);
    streamInfo[15] = char((samples >> 16) & 0xFF);
    streamInfo[16] = char((samples >> 8) & 0xFF);
    streamInfo[17] = char(samples & 0xFF);

    out.append(char(0x00)); // not last, type 0
    out.append(char(0));
    out.append(char(0));
    out.append(char(streamInfo.size()));
    out.append(streamInfo);

    // VORBIS_COMMENT
    QByteArray vc;
    auto writeLE32 = [](QByteArray &b, quint32 v) {
        b.append(char(v & 0xFF));
        b.append(char((v >> 8) & 0xFF));
        b.append(char((v >> 16) & 0xFF));
        b.append(char((v >> 24) & 0xFF));
    };
    writeLE32(vc, 0); // vendor len
    writeLE32(vc, 1); // 1 comment
    const QByteArray entry = QStringLiteral("TITLE=%1").arg(title).toUtf8();
    writeLE32(vc, quint32(entry.size()));
    vc.append(entry);

    out.append(char(0x04)); // not last, type 4
    out.append(char((vc.size() >> 16) & 0xFF));
    out.append(char((vc.size() >> 8) & 0xFF));
    out.append(char(vc.size() & 0xFF));
    out.append(vc);

    // PICTURE (type 6, last block)
    QByteArray pic;
    writeBE32(pic, 3); // front cover
    const QByteArray mime("image/png");
    writeBE32(pic, quint32(mime.size()));
    pic.append(mime);
    writeBE32(pic, 0); // desc len
    writeBE32(pic, 64);
    writeBE32(pic, 64);
    writeBE32(pic, 32);
    writeBE32(pic, 0);
    writeBE32(pic, quint32(png.size()));
    pic.append(png);

    out.append(char(0x86)); // last, type 6
    out.append(char((pic.size() >> 16) & 0xFF));
    out.append(char((pic.size() >> 8) & 0xFF));
    out.append(char(pic.size() & 0xFF));
    out.append(pic);

    return out;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // 1. Format utils
    expect(FormatUtils::formatDurationMs(65000) == QStringLiteral("01:05"), "formatDurationMs 01:05");
    expect(FormatUtils::formatDurationMs(3661000) == QStringLiteral("1:01:01"), "formatDurationMs 1:01:01");

    // 2. LRC parser
    const auto lines = parseLrc(QStringLiteral("[offset:500]\n[00:01.00][00:05.00]Hello\n[00:03.20]World\n"));
    expect(lines.size() == 3, "parseLrc line count");
    expect(lines.at(0).timeMs == 1500 && lines.at(0).text == QStringLiteral("Hello"), "parseLrc offset applied");
    expect(lines.at(1).timeMs == 3700 && lines.at(1).text == QStringLiteral("World"), "parseLrc sorted order");

    // 3. Local metadata & embedded cover (MP3 ID3v2.3 + FLAC PICTURE)
    QTemporaryDir tmp;
    expect(tmp.isValid(), "QTemporaryDir valid");
    const QByteArray png = makeTestPngBytes();

    const QString mp3Path = tmp.filePath(QStringLiteral("sample.mp3"));
    {
        QFile f(mp3Path);
        f.open(QIODevice::WriteOnly);
        f.write(makeId3v23Mp3(QStringLiteral("星光落海"), QStringLiteral("林海"), png));
        f.close();
    }
    const Track mp3Track = LocalMetadataReader::readTrackMetadata(mp3Path);
    expect(mp3Track.title == QStringLiteral("星光落海"), "MP3 ID3v2 title");
    expect(mp3Track.artist == QStringLiteral("林海"), "MP3 ID3v2 artist");
    expect(mp3Track.hasEmbeddedCover, "MP3 ID3v2 hasEmbeddedCover");
    const QImage mp3Cover = LocalMetadataReader::extractCoverImage(mp3Path);
    expect(!mp3Cover.isNull() && mp3Cover.size() == QSize(64, 64), "MP3 APIC cover extracted");

    const QString flacPath = tmp.filePath(QStringLiteral("sample.flac"));
    {
        QFile f(flacPath);
        f.open(QIODevice::WriteOnly);
        f.write(makeFlacWithPicture(QStringLiteral("夜行FLAC"), png));
        f.close();
    }
    const Track flacTrack = LocalMetadataReader::readTrackMetadata(flacPath);
    expect(flacTrack.title == QStringLiteral("夜行FLAC"), "FLAC Vorbis title");
    expect(flacTrack.durationMs == 10000, "FLAC STREAMINFO durationMs");
    const QImage flacCover = LocalMetadataReader::extractCoverImage(flacPath);
    expect(!flacCover.isNull() && flacCover.size() == QSize(64, 64), "FLAC PICTURE cover extracted");

    // 4. Playlist CRUD, reordering & JSON persistence
    const QString plJson = tmp.filePath(QStringLiteral("playlists.json"));
    PlaylistManager pm;
    pm.setCustomStoragePath(plJson);
    const QString plId = pm.createPlaylist(QStringLiteral("通勤歌单"), QStringLiteral("desc"), QStringLiteral("#0D9488"));
    expect(!plId.isEmpty(), "createPlaylist");

    Track t1 = mp3Track;
    Track t2 = flacTrack;
    pm.addTrack(plId, t1);
    pm.addTrack(plId, t2);
    expect(pm.findPlaylist(plId)->tracks.size() == 2, "playlist addTrack count");
    pm.moveTrack(plId, 1, 0);
    expect(pm.findPlaylist(plId)->tracks.at(0).id == t2.id, "playlist moveTrack reorder");

    PlaylistManager pm2;
    pm2.setCustomStoragePath(plJson);
    pm2.load();
    const Playlist *loaded = pm2.findPlaylist(plId);
    expect(loaded && loaded->tracks.size() == 2 && loaded->tracks.at(0).id == t2.id,
           "playlist persistence reload");
    expect(pm2.toggleFavorite(t1) && pm2.isFavorite(t1.id), "favorite toggle on");
    expect(!pm2.toggleFavorite(t1) && !pm2.isFavorite(t1.id), "favorite toggle off");

    return g_failed == 0 ? 0 : 1;
}
