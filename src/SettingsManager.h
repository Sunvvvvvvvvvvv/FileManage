#pragma once

#include <QString>
#include <QStringList>
#include <QList>
#include "AppShortcut.h"

class QSettings;

class SettingsManager
{
public:
    static SettingsManager& instance();

    void saveTabs(const QStringList &paths, int currentIndex);
    QStringList loadTabs(int &currentIndex);

    void saveShowHiddenFiles(bool show);
    bool loadShowHiddenFiles();

    void saveLockedTabs(const QList<int> &lockedIndices);
    QList<int> loadLockedTabs();

    void saveAppShortcuts(const QList<AppShortcut> &shortcuts);
    QList<AppShortcut> loadAppShortcuts();

    void saveIconSize(int size);
    int loadIconSize();

    void saveHotkey(const QString &hotkey);
    QString loadHotkey();

    void saveMinimizeToTray(bool minimize);
    bool loadMinimizeToTray();

    void saveMouseMiddleButton(bool enable);
    bool loadMouseMiddleButton();

    void saveSplitModes(const QList<int> &splitModes);
    QList<int> loadSplitModes();

    void saveSecondaryPaths(const QStringList &paths);
    QStringList loadSecondaryPaths();

    void saveThirdPaths(const QStringList &paths);
    QStringList loadThirdPaths();

    void saveFourthPaths(const QStringList &paths);
    QStringList loadFourthPaths();

    void saveTabTypes(const QList<int> &types);
    QList<int> loadTabTypes();

    void saveNoteContents(const QStringList &contents);
    QStringList loadNoteContents();

    void saveTheme(int theme);
    int loadTheme();

    QString configFilePath() const;

private:
    SettingsManager();
    ~SettingsManager();
    SettingsManager(const SettingsManager&) = delete;
    SettingsManager& operator=(const SettingsManager&) = delete;

    QSettings *m_settings = nullptr;
};