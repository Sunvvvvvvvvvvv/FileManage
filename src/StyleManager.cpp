#include "StyleManager.h"
#include <QFile>
#include <QCoreApplication>
#include <QDir>

StyleManager& StyleManager::instance()
{
    static StyleManager instance;
    return instance;
}

StyleManager::StyleManager()
{
    loadStyleSheet();
}

StyleManager::~StyleManager()
{
}

bool StyleManager::loadStyleSheet()
{
    QString filePath = styleFilePath();

    QFile file(filePath);
    if (!file.exists()) {
        return false;
    }

    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        return false;
    }

    m_styleSheet = QString::fromUtf8(file.readAll());
    file.close();

    return true;
}

QString StyleManager::styleSheet() const
{
    return m_styleSheet;
}

QString StyleManager::styleFilePath() const
{
    QDir appDir(QCoreApplication::applicationDirPath());

    if (appDir.exists(QStringLiteral("style.qss"))) {
        return appDir.filePath(QStringLiteral("style.qss"));
    }

    QDir resourcesDir(appDir);
    if (resourcesDir.cd(QStringLiteral("resources"))) {
        if (resourcesDir.exists(QStringLiteral("style.qss"))) {
            return resourcesDir.filePath(QStringLiteral("style.qss"));
        }
    }

    QDir buildDir(QCoreApplication::applicationDirPath());
    while (buildDir.cdUp()) {
        QDir testDir(buildDir);
        if (testDir.cd(QStringLiteral("resources"))) {
            if (testDir.exists(QStringLiteral("style.qss"))) {
                return testDir.filePath(QStringLiteral("style.qss"));
            }
        }
    }

    return QStringLiteral(":/style.qss");
}