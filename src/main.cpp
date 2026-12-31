#include <QApplication>
#include <QStringList>
#include <QTimer>

#include "ui/mainwindow/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("LeleMusic"));
    app.setApplicationName(QStringLiteral("LelePulse"));

    const QStringList args = app.arguments();
    const int verifyIdx = args.indexOf(QStringLiteral("--verify-ui"));
    const bool verify = verifyIdx >= 0 && verifyIdx + 1 < args.size();
    // Keep demo favorites out of the listener's profile.
    if (verify)
        app.setApplicationName(QStringLiteral("LelePulseUiVerification"));
    MainWindow window;
    if (verify) {
        window.setAttribute(Qt::WA_DontShowOnScreen);
        const QString outDir = args.at(verifyIdx + 1);
        QTimer::singleShot(80, &window, [&window, outDir, &app]() {
            window.runUiVerification(outDir);
            app.quit();
        });
        return app.exec();
    }

    window.show();
    return app.exec();
}
