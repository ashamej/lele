#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QTimer>
#include <QUrl>
#include <iostream>

#include "core/playlist/playlistmanager.h"
#include "data/metadata/locallibrarymanager.h"
#include "server/apiserver.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("LeleMusic"));
    app.setApplicationName(QStringLiteral("LelePulse"));
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Lele Pulse Music Backend HTTP Server"));
    parser.addHelpOption();

    QCommandLineOption portOpt(QStringLiteral("port"),
                               QStringLiteral("HTTP server listen port (default 18765)."),
                               QStringLiteral("port"),
                               QStringLiteral("18765"));
    QCommandLineOption staticOpt(QStringLiteral("static-dir"),
                                 QStringLiteral("Path to built frontend static directory."),
                                 QStringLiteral("dir"));
    QCommandLineOption openOpt(QStringLiteral("open"),
                               QStringLiteral("Open browser automatically after server starts (default enabled)."));
    QCommandLineOption noOpenOpt(QStringLiteral("no-open"),
                                 QStringLiteral("Do not open browser automatically."));
    parser.addOption(portOpt);
    parser.addOption(staticOpt);
    parser.addOption(openOpt);
    parser.addOption(noOpenOpt);
    parser.process(app);

    bool ok = false;
    quint16 port = parser.value(portOpt).toUShort(&ok);
    if (!ok || port == 0)
        port = 18765;

    QString staticDir = parser.value(staticOpt).trimmed();
    if (staticDir.isEmpty()) {
        const QString appDir = QCoreApplication::applicationDirPath();
        const QStringList candidates{
            QDir::cleanPath(appDir + QStringLiteral("/dist")),
            QDir::cleanPath(appDir + QStringLiteral("/../../frontend/dist")),
            QDir::cleanPath(appDir + QStringLiteral("/../frontend/dist")),
            QDir::cleanPath(QDir::currentPath() + QStringLiteral("/frontend/dist")),
        };
        for (const QString &c : candidates) {
            if (QFileInfo::exists(QDir(c).filePath(QStringLiteral("index.html")))) {
                staticDir = c;
                break;
            }
        }
        if (staticDir.isEmpty())
            staticDir = candidates.first();
    }

    LocalLibraryManager library;
    library.load();

    PlaylistManager playlists;
    playlists.load();

    ApiServer server(&library, &playlists, staticDir);
    if (!server.start(port)) {
        return 1;
    }

    const QUrl url(QStringLiteral("http://127.0.0.1:%1").arg(server.port()));
    std::cout << "乐乐声场 (Lele Pulse) 已启动: " << url.toString().toStdString() << std::endl;
    std::cout << "关闭此窗口即可退出服务。" << std::endl;
    std::cout.flush();

    if (!parser.isSet(noOpenOpt)) {
        QTimer::singleShot(350, &app, [url]() {
            QDesktopServices::openUrl(url);
        });
    }

    return app.exec();
}
