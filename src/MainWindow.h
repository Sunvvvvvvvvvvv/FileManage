#pragma once

#include <QMainWindow>
#include <QActionGroup>
#include <QHBoxLayout>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QKeySequence>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "TabWidget.h"
#include "FileOperationManager.h"
#include "AppLauncherWidget.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void onNewTab();
    void onCloseTab();
    void onExit();
    void onViewModeTriggered(QAction *action);
    void onCurrentPathChanged(const QString &path);
    void onSelectionChanged();

    void onCopy();
    void onPaste();
    void onCut();
    void onDelete();
    void onRename();
    void onNewFolder();

    void onShowHiddenFiles(bool show);
    void onIconSizeChanged(int size);
    void onHotkeyChanged(const QKeySequence &keySequence);
    void onMinimizeToTrayChanged(bool minimize);
    void onMouseMiddleButtonChanged(bool enable);
    void onThemeChanged(int theme);

    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
    void onShowWindow();
    void onTrayQuit();
    void toggleWindowVisibility();

private:
    void createActions();
    void updateActions();
    void setupTrayIcon();
    void registerGlobalHotkey();
    void unregisterGlobalHotkey();

    bool m_mouseMiddleButton = false;

    TabWidget *m_tabWidget = nullptr;
    FileOperationManager *m_fileOpManager = nullptr;
    AppLauncherWidget *m_appLauncher = nullptr;

    QAction *m_actNewTab = nullptr;
    QAction *m_actCloseTab = nullptr;
    QAction *m_actExit = nullptr;

    QAction *m_actCopy = nullptr;
    QAction *m_actPaste = nullptr;
    QAction *m_actCut = nullptr;
    QAction *m_actDelete = nullptr;
    QAction *m_actRename = nullptr;
    QAction *m_actNewFolder = nullptr;

    QActionGroup *m_viewGroup = nullptr;
    QAction *m_actIconView = nullptr;
    QAction *m_actListView = nullptr;
    QAction *m_actDetailView = nullptr;

    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_trayMenu = nullptr;
    bool m_minimizeToTray = true;
    QKeySequence m_hotkey;
    int m_hotkeyId = 0;

#ifdef Q_OS_WIN
    HWND m_hotkeyHwnd = nullptr;
    static LRESULT CALLBACK hotkeyWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void createHotkeyWindow();
    void destroyHotkeyWindow();

    HHOOK m_mouseHook = nullptr;
    static LRESULT CALLBACK mouseHookProc(int nCode, WPARAM wParam, LPARAM lParam);
    void installMouseHook();
    void removeMouseHook();
#endif
};
