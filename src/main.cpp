#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    // Create the Qt application object.
    QApplication a(argc, argv);
    // Application name and version.
    QApplication::setApplicationName("MDNova");
    QApplication::setApplicationVersion(APP_VERSION);

    // Default icon for every window (loaded from the Qt resource file images.qrc).
    a.setWindowIcon(QIcon(":/icons/images/mdnova-256.png"));

    // Create and show the main window, then run the event loop until the app is closed.
    MainWindow w;
    w.show();
    return a.exec();
}
