#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Notepad11"));
    app.setOrganizationName(QStringLiteral("Notepad11"));

    MainWindow window;
    window.show();
    return app.exec();
}
