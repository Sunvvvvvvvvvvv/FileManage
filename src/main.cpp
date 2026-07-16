#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FileManage"));
    app.setOrganizationName(QStringLiteral("SunCode"));

    MainWindow window;
    window.show();

    return app.exec();
}
