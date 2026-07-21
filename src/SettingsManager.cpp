#include "SettingsManager.h"
#include <QSettings>
#include <QCoreApplication>
#include <QDir>

SettingsManager& SettingsManager::instance()
{
    static SettingsManager instance;
    return instance;
}

SettingsManager::SettingsManager()
{
    m_settings = new QSettings(QSettings::IniFormat, QSettings::UserScope,
                               QCoreApplication::organizationName(),
                               QCoreApplication::applicationName());
}

SettingsManager::~SettingsManager()
{
    delete m_settings;
}

void SettingsManager::saveTabs(const QStringList &paths, int currentIndex)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    m_settings->setValue(QStringLiteral("paths"), paths);
    m_settings->setValue(QStringLiteral("currentIndex"), currentIndex);
    m_settings->endGroup();
    m_settings->sync();
}

QStringList SettingsManager::loadTabs(int &currentIndex)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QStringList paths = m_settings->value(QStringLiteral("paths")).toStringList();
    currentIndex = m_settings->value(QStringLiteral("currentIndex"), 0).toInt();
    m_settings->endGroup();

    // 如果没有保存的标签页，返回默认路径
    if (paths.isEmpty()) {
        paths.append(QDir::homePath());
        currentIndex = 0;
    }

    return paths;
}

void SettingsManager::saveShowHiddenFiles(bool show)
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    m_settings->setValue(QStringLiteral("showHiddenFiles"), show);
    m_settings->endGroup();
    m_settings->sync();
}

bool SettingsManager::loadShowHiddenFiles()
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    bool show = m_settings->value(QStringLiteral("showHiddenFiles"), false).toBool();
    m_settings->endGroup();
    return show;
}

void SettingsManager::saveLockedTabs(const QList<int> &lockedIndices)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QVariantList list;
    for (int idx : lockedIndices) {
        list.append(idx);
    }
    m_settings->setValue(QStringLiteral("lockedIndices"), list);
    m_settings->endGroup();
    m_settings->sync();
}

QList<int> SettingsManager::loadLockedTabs()
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QVariantList list = m_settings->value(QStringLiteral("lockedIndices")).toList();
    m_settings->endGroup();

    QList<int> lockedIndices;
    for (const QVariant &v : list) {
        bool ok = false;
        int idx = v.toInt(&ok);
        if (ok) {
            lockedIndices.append(idx);
        }
    }
    return lockedIndices;
}

void SettingsManager::saveAppShortcuts(const QList<AppShortcut> &shortcuts)
{
    m_settings->beginGroup(QStringLiteral("AppShortcuts"));
    m_settings->remove(QStringLiteral("count"));
    for (int i = 0; i < shortcuts.size(); ++i) {
        QString prefix = QStringLiteral("shortcut_%1_").arg(i);
        m_settings->setValue(prefix + QStringLiteral("name"), shortcuts[i].name);
        m_settings->setValue(prefix + QStringLiteral("path"), shortcuts[i].path);
        m_settings->setValue(prefix + QStringLiteral("iconPath"), shortcuts[i].iconPath);
    }
    m_settings->setValue(QStringLiteral("count"), shortcuts.size());
    m_settings->endGroup();
    m_settings->sync();
}

QList<AppShortcut> SettingsManager::loadAppShortcuts()
{
    QList<AppShortcut> shortcuts;

    m_settings->beginGroup(QStringLiteral("AppShortcuts"));
    int count = m_settings->value(QStringLiteral("count"), 0).toInt();
    for (int i = 0; i < count; ++i) {
        QString prefix = QStringLiteral("shortcut_%1_").arg(i);
        AppShortcut shortcut;
        shortcut.name = m_settings->value(prefix + QStringLiteral("name")).toString();
        shortcut.path = m_settings->value(prefix + QStringLiteral("path")).toString();
        shortcut.iconPath = m_settings->value(prefix + QStringLiteral("iconPath")).toString();
        if (!shortcut.path.isEmpty()) {
            shortcuts.append(shortcut);
        }
    }
    m_settings->endGroup();

    return shortcuts;
}

void SettingsManager::saveIconSize(int size)
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    m_settings->setValue(QStringLiteral("iconSize"), size);
    m_settings->endGroup();
    m_settings->sync();
}

int SettingsManager::loadIconSize()
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    int size = m_settings->value(QStringLiteral("iconSize"), 32).toInt();
    m_settings->endGroup();
    return size;
}

void SettingsManager::saveHotkey(const QString &hotkey)
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    m_settings->setValue(QStringLiteral("hotkey"), hotkey);
    m_settings->endGroup();
    m_settings->sync();
}

QString SettingsManager::loadHotkey()
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    QString hotkey = m_settings->value(QStringLiteral("hotkey"), QStringLiteral("Ctrl+Shift+F")).toString();
    m_settings->endGroup();
    return hotkey;
}

void SettingsManager::saveMinimizeToTray(bool minimize)
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    m_settings->setValue(QStringLiteral("minimizeToTray"), minimize);
    m_settings->endGroup();
    m_settings->sync();
}

bool SettingsManager::loadMinimizeToTray()
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    bool minimize = m_settings->value(QStringLiteral("minimizeToTray"), true).toBool();
    m_settings->endGroup();
    return minimize;
}

void SettingsManager::saveMouseMiddleButton(bool enable)
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    m_settings->setValue(QStringLiteral("mouseMiddleButton"), enable);
    m_settings->endGroup();
    m_settings->sync();
}

bool SettingsManager::loadMouseMiddleButton()
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    bool enable = m_settings->value(QStringLiteral("mouseMiddleButton"), false).toBool();
    m_settings->endGroup();
    return enable;
}

void SettingsManager::saveSplitModes(const QList<int> &splitModes)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QVariantList list;
    for (int mode : splitModes) {
        list.append(mode);
    }
    m_settings->setValue(QStringLiteral("splitModes"), list);
    m_settings->endGroup();
    m_settings->sync();
}

QList<int> SettingsManager::loadSplitModes()
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QVariantList list = m_settings->value(QStringLiteral("splitModes")).toList();
    m_settings->endGroup();

    QList<int> modes;
    for (const QVariant &v : list) {
        bool ok = false;
        int mode = v.toInt(&ok);
        if (ok) {
            modes.append(mode);
        }
    }
    return modes;
}

void SettingsManager::saveSecondaryPaths(const QStringList &paths)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    m_settings->setValue(QStringLiteral("secondaryPaths"), paths);
    m_settings->endGroup();
    m_settings->sync();
}

QStringList SettingsManager::loadSecondaryPaths()
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QStringList paths = m_settings->value(QStringLiteral("secondaryPaths")).toStringList();
    m_settings->endGroup();
    return paths;
}

void SettingsManager::saveThirdPaths(const QStringList &paths)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    m_settings->setValue(QStringLiteral("thirdPaths"), paths);
    m_settings->endGroup();
    m_settings->sync();
}

QStringList SettingsManager::loadThirdPaths()
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QStringList paths = m_settings->value(QStringLiteral("thirdPaths")).toStringList();
    m_settings->endGroup();
    return paths;
}

void SettingsManager::saveFourthPaths(const QStringList &paths)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    m_settings->setValue(QStringLiteral("fourthPaths"), paths);
    m_settings->endGroup();
    m_settings->sync();
}

QStringList SettingsManager::loadFourthPaths()
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QStringList paths = m_settings->value(QStringLiteral("fourthPaths")).toStringList();
    m_settings->endGroup();
    return paths;
}

void SettingsManager::saveTabTypes(const QList<int> &types)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QVariantList list;
    for (int type : types) {
        list.append(type);
    }
    m_settings->setValue(QStringLiteral("tabTypes"), list);
    m_settings->endGroup();
    m_settings->sync();
}

QList<int> SettingsManager::loadTabTypes()
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QVariantList list = m_settings->value(QStringLiteral("tabTypes")).toList();
    m_settings->endGroup();

    QList<int> types;
    for (const QVariant &v : list) {
        bool ok = false;
        int type = v.toInt(&ok);
        if (ok) {
            types.append(type);
        }
    }
    return types;
}

void SettingsManager::saveNoteContents(const QStringList &contents)
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    m_settings->setValue(QStringLiteral("noteContents"), contents);
    m_settings->endGroup();
    m_settings->sync();
}

QStringList SettingsManager::loadNoteContents()
{
    m_settings->beginGroup(QStringLiteral("Tabs"));
    QStringList contents = m_settings->value(QStringLiteral("noteContents")).toStringList();
    m_settings->endGroup();
    return contents;
}

void SettingsManager::saveTheme(int theme)
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    m_settings->setValue(QStringLiteral("theme"), theme);
    m_settings->endGroup();
    m_settings->sync();
}

int SettingsManager::loadTheme()
{
    m_settings->beginGroup(QStringLiteral("Settings"));
    int theme = m_settings->value(QStringLiteral("theme"), 0).toInt();
    m_settings->endGroup();
    return theme;
}

QString SettingsManager::configFilePath() const
{
    return m_settings->fileName();
}