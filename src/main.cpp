#include <QApplication>
#include <QStringList>
#include <QTimer>

#include "ui/mainwindow/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("LeleMusic"));
    app.setApplicationName(QStringLiteral("LelePulse"));

    MainWindow window;

    const QStringList args = app.arguments();
    const int verifyIdx = args.indexOf(QStringLiteral("--verify-ui"));
    if (verifyIdx >= 0 && verifyIdx + 1 < args.size()) {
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
