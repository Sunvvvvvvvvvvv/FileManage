#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include "MainWindow.h"
#include "StyleManager.h"
#include "SettingsManager.h"
#include <QSvgRenderer>
#include <QPixmap>
#include <QDir>
#include <QPainter>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FileManage"));
    app.setOrganizationName(QStringLiteral("SunCode"));

    QString iconPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("resources/folder.svg"));
    if (!QFile::exists(iconPath)) {
        iconPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("folder.svg"));
    }

    if (QFile::exists(iconPath)) {
        QPixmap pixmap(256, 256);
        pixmap.fill(Qt::transparent);
        QSvgRenderer renderer(iconPath);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        app.setWindowIcon(QIcon(pixmap));
    }

    int savedTheme = SettingsManager::instance().loadTheme();
    StyleManager::instance().applyTheme(static_cast<StyleManager::Theme>(savedTheme));

    MainWindow window;
    window.show();

    return app.exec();
}