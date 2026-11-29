#include "MainWindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Notepad11"));
    app.setOrganizationName(QStringLiteral("Notepad11"));
    app.setWindowIcon(QIcon(QStringLiteral(":/logo/logo")));

    MainWindow window;
    window.show();
    return app.exec();
}
