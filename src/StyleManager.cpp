#include "StyleManager.h"
#include <QFile>
#include <QApplication>
#include <QCoreApplication>
#include <QPalette>
#include <QDir>

StyleManager& StyleManager::instance()
{
    static StyleManager instance;
    return instance;
}

StyleManager::StyleManager()
{
    loadStyleSheet(DarkTheme);
}

StyleManager::~StyleManager()
{
}

bool StyleManager::loadStyleSheet(Theme theme)
{
    QString fileName = (theme == DarkTheme) ? QStringLiteral("dark.qss") : QStringLiteral("light.qss");
    QString filePath = resolveThemePath(fileName);

    QFile file(filePath);
    if (!file.exists()) {
        return false;
    }

    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        return false;
    }

    m_styleSheet = QString::fromUtf8(file.readAll());
    file.close();
    m_currentTheme = theme;

    return true;
}

void StyleManager::applyTheme(Theme theme)
{
    if (loadStyleSheet(theme)) {
        qApp->setStyleSheet(m_styleSheet);
    }

    // 设置 QPalette 以配合自定义绘制的 delegate
    QPalette pal = qApp->palette();
    if (theme == DarkTheme) {
        pal.setColor(QPalette::Window, QColor("#1e1e1e"));
        pal.setColor(QPalette::WindowText, QColor("#d4d4d4"));
        pal.setColor(QPalette::Base, QColor("#1e1e1e"));
        pal.setColor(QPalette::AlternateBase, QColor("#2d2d2d"));
        pal.setColor(QPalette::Text, QColor("#d4d4d4"));
        pal.setColor(QPalette::Button, QColor("#3c3c3c"));
        pal.setColor(QPalette::ButtonText, QColor("#d4d4d4"));
        pal.setColor(QPalette::Highlight, QColor("#094771"));
        pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
        pal.setColor(QPalette::ToolTipBase, QColor("#2d2d2d"));
        pal.setColor(QPalette::ToolTipText, QColor("#d4d4d4"));
    } else {
        pal.setColor(QPalette::Window, QColor("#f5f5f5"));
        pal.setColor(QPalette::WindowText, QColor("#1e1e1e"));
        pal.setColor(QPalette::Base, QColor("#ffffff"));
        pal.setColor(QPalette::AlternateBase, QColor("#f5f5f5"));
        pal.setColor(QPalette::Text, QColor("#1e1e1e"));
        pal.setColor(QPalette::Button, QColor("#f0f0f0"));
        pal.setColor(QPalette::ButtonText, QColor("#1e1e1e"));
        pal.setColor(QPalette::Highlight, QColor("#0078d4"));
        pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
        pal.setColor(QPalette::ToolTipBase, QColor("#ffffff"));
        pal.setColor(QPalette::ToolTipText, QColor("#1e1e1e"));
    }
    qApp->setPalette(pal);
}

QString StyleManager::styleSheet() const
{
    return m_styleSheet;
}

QString StyleManager::themeName(Theme theme)
{
    switch (theme) {
    case DarkTheme: return QStringLiteral("dark");
    case LightTheme: return QStringLiteral("light");
    }
    return QStringLiteral("dark");
}

QString StyleManager::resolveThemePath(const QString &fileName) const
{
    QDir appDir(QCoreApplication::applicationDirPath());

    // 1. 同目录
    if (appDir.exists(fileName)) {
        return appDir.filePath(fileName);
    }

    // 2. resources 子目录
    QDir resourcesDir(appDir);
    if (resourcesDir.cd(QStringLiteral("resources"))) {
        if (resourcesDir.exists(fileName)) {
            return resourcesDir.filePath(fileName);
        }
    }

    // 3. 上级目录的 resources
    QDir buildDir(QCoreApplication::applicationDirPath());
    while (buildDir.cdUp()) {
        QDir testDir(buildDir);
        if (testDir.cd(QStringLiteral("resources"))) {
            if (testDir.exists(fileName)) {
                return testDir.filePath(fileName);
            }
        }
    }

    return appDir.filePath(fileName);
}
