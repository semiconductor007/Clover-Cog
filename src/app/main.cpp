#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("CloverCog"));
    QApplication::setApplicationName(QStringLiteral("Clover-Cog"));


    const auto mode = app.arguments().contains(QStringLiteral("--demo"))
        ? MainWindow::Mode::Demo : MainWindow::Mode::Play;
    MainWindow mainWindow(nullptr, mode);
    mainWindow.showFullScreen();

    return app.exec();
}
