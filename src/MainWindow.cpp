#include "MainWindow.h"
#include "FileBrowserWidget.h"
#include "SplitViewContainer.h"
#include "SettingsManager.h"
#include "StyleManager.h"
#include <QMessageBox>
#include <QInputDialog>
#include <QCloseEvent>
#include <QShowEvent>
#include <QApplication>
#include <QWidget>
#include <QFileInfo>
#include <QDir>
#include <QFile>
#include <QCoreApplication>
#include <QSvgRenderer>
#include <QPainter>

#ifdef Q_OS_WIN
#include <windows.h>
#define HOTKEY_ID 1001
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("文件管理器"));
    resize(1200, 800);

    m_fileOpManager = new FileOperationManager(this);

    createActions();

    m_tabWidget = new TabWidget(this);
    connect(m_tabWidget, &QTabWidget::currentChanged, this, [this](int) {
        onSelectionChanged();
    });

    m_appLauncher = new AppLauncherWidget(this);
    connect(m_appLauncher, &AppLauncherWidget::showHiddenFilesChanged, this, &MainWindow::onShowHiddenFiles);
    connect(m_appLauncher, &AppLauncherWidget::iconSizeChanged, this, &MainWindow::onIconSizeChanged);
    connect(m_appLauncher, &AppLauncherWidget::hotkeyChanged, this, &MainWindow::onHotkeyChanged);
    connect(m_appLauncher, &AppLauncherWidget::minimizeToTrayChanged, this, &MainWindow::onMinimizeToTrayChanged);
    connect(m_appLauncher, &AppLauncherWidget::mouseMiddleButtonChanged, this, &MainWindow::onMouseMiddleButtonChanged);
    connect(m_appLauncher, &AppLauncherWidget::themeChanged, this, &MainWindow::onThemeChanged);

    QList<AppShortcut> shortcuts = SettingsManager::instance().loadAppShortcuts();
    m_appLauncher->loadShortcuts(shortcuts);

    QWidget *centralWidget = new QWidget(this);
    QHBoxLayout *centralLayout = new QHBoxLayout(centralWidget);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(m_appLauncher);
    centralLayout->addWidget(m_tabWidget);

    setCentralWidget(centralWidget);

    int currentIndex = 0;
    QStringList paths = SettingsManager::instance().loadTabs(currentIndex);
    QList<int> lockedIndices = SettingsManager::instance().loadLockedTabs();
    QList<int> splitModes = SettingsManager::instance().loadSplitModes();
    QStringList secondaryPaths = SettingsManager::instance().loadSecondaryPaths();
    QStringList thirdPaths = SettingsManager::instance().loadThirdPaths();
    QStringList fourthPaths = SettingsManager::instance().loadFourthPaths();
    QList<int> tabTypes = SettingsManager::instance().loadTabTypes();
    QStringList noteContents = SettingsManager::instance().loadNoteContents();
    m_tabWidget->restoreTabs(paths, currentIndex, lockedIndices, splitModes,
                             secondaryPaths, thirdPaths, fourthPaths,
                             tabTypes, noteContents);

    bool showHidden = SettingsManager::instance().loadShowHiddenFiles();
    onShowHiddenFiles(showHidden);

    int iconSize = SettingsManager::instance().loadIconSize();
    onIconSizeChanged(iconSize);

    m_minimizeToTray = SettingsManager::instance().loadMinimizeToTray();

    setupTrayIcon();

    QString hotkeyStr = SettingsManager::instance().loadHotkey();
    m_hotkey = QKeySequence::fromString(hotkeyStr);
    registerGlobalHotkey();

    m_mouseMiddleButton = SettingsManager::instance().loadMouseMiddleButton();
    if (m_mouseMiddleButton) {
        installMouseHook();
    }

    updateActions();
}

MainWindow::~MainWindow()
{
    removeMouseHook();
    unregisterGlobalHotkey();
    destroyHotkeyWindow();
}

void MainWindow::createActions()
{
    m_actNewTab = new QAction(QStringLiteral("新建标签页"), this);
    m_actNewTab->setShortcut(QKeySequence::AddTab);
    connect(m_actNewTab, &QAction::triggered, this, &MainWindow::onNewTab);

    m_actCloseTab = new QAction(QStringLiteral("关闭标签页"), this);
    m_actCloseTab->setShortcut(QKeySequence::Close);
    connect(m_actCloseTab, &QAction::triggered, this, &MainWindow::onCloseTab);

    m_actExit = new QAction(QStringLiteral("退出"), this);
    m_actExit->setShortcut(QKeySequence::Quit);
    connect(m_actExit, &QAction::triggered, this, &MainWindow::onExit);

    m_actCopy = new QAction(QStringLiteral("复制"), this);
    m_actCopy->setShortcut(QKeySequence::Copy);
    connect(m_actCopy, &QAction::triggered, this, &MainWindow::onCopy);

    m_actPaste = new QAction(QStringLiteral("粘贴"), this);
    m_actPaste->setShortcut(QKeySequence::Paste);
    connect(m_actPaste, &QAction::triggered, this, &MainWindow::onPaste);

    m_actCut = new QAction(QStringLiteral("剪切"), this);
    m_actCut->setShortcut(QKeySequence::Cut);
    connect(m_actCut, &QAction::triggered, this, &MainWindow::onCut);

    m_actDelete = new QAction(QStringLiteral("删除"), this);
    m_actDelete->setShortcut(QKeySequence::Delete);
    connect(m_actDelete, &QAction::triggered, this, &MainWindow::onDelete);

    m_actRename = new QAction(QStringLiteral("重命名"), this);
    m_actRename->setShortcut(QKeySequence(Qt::Key_F2));
    connect(m_actRename, &QAction::triggered, this, &MainWindow::onRename);

    m_actNewFolder = new QAction(QStringLiteral("新建文件夹"), this);
    m_actNewFolder->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    connect(m_actNewFolder, &QAction::triggered, this, &MainWindow::onNewFolder);

    m_viewGroup = new QActionGroup(this);
    m_viewGroup->setExclusive(true);

    m_actIconView = new QAction(QStringLiteral("图标视图"), m_viewGroup);
    m_actIconView->setCheckable(true);
    m_actIconView->setData(static_cast<int>(FileListView::IconMode));

    m_actListView = new QAction(QStringLiteral("列表视图"), m_viewGroup);
    m_actListView->setCheckable(true);
    m_actListView->setData(static_cast<int>(FileListView::ListMode));

    m_actDetailView = new QAction(QStringLiteral("详细信息"), m_viewGroup);
    m_actDetailView->setCheckable(true);
    m_actDetailView->setData(static_cast<int>(FileListView::DetailMode));
    m_actDetailView->setChecked(true);

    connect(m_viewGroup, &QActionGroup::triggered, this, &MainWindow::onViewModeTriggered);

    addAction(m_actNewTab);
    addAction(m_actCloseTab);
    addAction(m_actExit);
    addAction(m_actCopy);
    addAction(m_actPaste);
    addAction(m_actCut);
    addAction(m_actDelete);
    addAction(m_actRename);
    addAction(m_actNewFolder);
    addAction(m_actIconView);
    addAction(m_actListView);
    addAction(m_actDetailView);
}

void MainWindow::updateActions()
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    bool hasSelection = browser && !browser->selectedFiles().isEmpty();

    m_actCopy->setEnabled(hasSelection);
    m_actCut->setEnabled(hasSelection);
    m_actDelete->setEnabled(hasSelection);
    m_actRename->setEnabled(hasSelection && browser->selectedFiles().size() == 1);
    m_actPaste->setEnabled(m_fileOpManager->hasClipboardFiles());
}

void MainWindow::onNewTab()
{
    m_tabWidget->addNewTab();
}

void MainWindow::onCloseTab()
{
    m_tabWidget->closeCurrentTab();
}

void MainWindow::onExit()
{
    m_minimizeToTray = false;
    close();
}

void MainWindow::onViewModeTriggered(QAction *action)
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (!browser) return;

    FileListView::ViewMode mode = static_cast<FileListView::ViewMode>(action->data().toInt());
    browser->setViewMode(mode);
}

void MainWindow::onCurrentPathChanged(const QString &path)
{
    (void)path;
    updateActions();
}

void MainWindow::onSelectionChanged()
{
    updateActions();
}

void MainWindow::onCopy()
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (!browser) return;

    QList<QFileInfo> files = browser->selectedFiles();
    if (!files.isEmpty()) {
        m_fileOpManager->copyFiles(files);
        updateActions();
    }
}

void MainWindow::onPaste()
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (!browser) return;

    QString targetDir = browser->currentPath();
    if (m_fileOpManager->pasteFiles(targetDir)) {
        browser->refresh();
    }
    updateActions();
}

void MainWindow::onCut()
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (!browser) return;

    QList<QFileInfo> files = browser->selectedFiles();
    if (!files.isEmpty()) {
        m_fileOpManager->cutFiles(files);
        updateActions();
    }
}

void MainWindow::onDelete()
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (!browser) return;

    QList<QFileInfo> files = browser->selectedFiles();
    if (files.isEmpty()) return;

    int ret = QMessageBox::question(this, QStringLiteral("确认删除"),
        QStringLiteral("确定要删除选中的 %1 个项目吗？").arg(files.size()),
        QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        if (m_fileOpManager->deleteFiles(files)) {
            browser->refresh();
        }
    }
    updateActions();
}

void MainWindow::onRename()
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (!browser) return;

    QList<QFileInfo> files = browser->selectedFiles();
    if (files.size() != 1) return;

    QFileInfo file = files.first();
    QString newName = QInputDialog::getText(this, QStringLiteral("重命名"),
        QStringLiteral("新名称:"), QLineEdit::Normal, file.fileName());

    if (!newName.isEmpty() && newName != file.fileName()) {
        if (m_fileOpManager->renameFile(file, newName)) {
            browser->refresh();
        }
    }
}

void MainWindow::onNewFolder()
{
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (!browser) return;

    QString name = QInputDialog::getText(this, QStringLiteral("新建文件夹"),
        QStringLiteral("文件夹名称:"), QLineEdit::Normal, QStringLiteral("新建文件夹"));

    if (!name.isEmpty()) {
        if (m_fileOpManager->createFolder(browser->currentPath(), name)) {
            browser->refresh();
        }
    }
}

void MainWindow::onShowHiddenFiles(bool show)
{
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        SplitViewContainer *container = m_tabWidget->containerAt(i);
        if (container) {
            container->setShowHiddenFiles(show);
        }
    }
    SettingsManager::instance().saveShowHiddenFiles(show);
}

void MainWindow::onIconSizeChanged(int size)
{
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        SplitViewContainer *container = m_tabWidget->containerAt(i);
        if (container) {
            container->setIconSize(size);
        }
    }
    SettingsManager::instance().saveIconSize(size);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_minimizeToTray) {
        hide();
        event->ignore();
        return;
    }

    QStringList paths = m_tabWidget->allTabPaths();
    int currentIndex = m_tabWidget->currentIndex();
    QList<int> lockedIndices = m_tabWidget->lockedTabIndices();
    QList<int> splitModes = m_tabWidget->tabSplitModes();
    QStringList secondaryPaths = m_tabWidget->allTabSplitPaths();
    QStringList thirdPaths = m_tabWidget->allTabThirdPaths();
    QStringList fourthPaths = m_tabWidget->allTabFourthPaths();
    QList<int> tabTypes = m_tabWidget->tabTypes();
    QStringList noteContents = m_tabWidget->allNoteContents();
    SettingsManager::instance().saveTabs(paths, currentIndex);
    SettingsManager::instance().saveLockedTabs(lockedIndices);
    SettingsManager::instance().saveSplitModes(splitModes);
    SettingsManager::instance().saveSecondaryPaths(secondaryPaths);
    SettingsManager::instance().saveThirdPaths(thirdPaths);
    SettingsManager::instance().saveFourthPaths(fourthPaths);
    SettingsManager::instance().saveTabTypes(tabTypes);
    SettingsManager::instance().saveNoteContents(noteContents);

    if (m_appLauncher) {
        QList<AppShortcut> shortcuts = m_appLauncher->shortcuts();
        SettingsManager::instance().saveAppShortcuts(shortcuts);
    }

    event->accept();
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    if (!m_hotkeyHwnd) {
        registerGlobalHotkey();
    }
}

void MainWindow::setupTrayIcon()
{
    m_trayMenu = new QMenu(this);
    m_trayMenu->addAction(QStringLiteral("显示窗口"), this, &MainWindow::onShowWindow);
    m_trayMenu->addSeparator();
    m_trayMenu->addAction(QStringLiteral("退出"), this, &MainWindow::onTrayQuit);

    QString iconPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("resources/folder.svg"));
    if (!QFile::exists(iconPath)) {
        iconPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("folder.svg"));
    }

    QIcon trayIcon;
    if (QFile::exists(iconPath)) {
        QPixmap pixmap(32, 32);
        pixmap.fill(Qt::transparent);
        QSvgRenderer renderer(iconPath);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        trayIcon = QIcon(pixmap);
    } else {
        trayIcon = QApplication::style()->standardIcon(QStyle::SP_DirIcon);
    }

    m_trayIcon = new QSystemTrayIcon(trayIcon, this);
    m_trayIcon->setToolTip(QStringLiteral("文件管理器"));
    m_trayIcon->setContextMenu(m_trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::onTrayIconActivated);
    m_trayIcon->show();
}

void MainWindow::registerGlobalHotkey()
{
#ifdef Q_OS_WIN
    unregisterGlobalHotkey();
    createHotkeyWindow();

    if (m_hotkey.isEmpty() || !m_hotkeyHwnd) return;

    int key = m_hotkey[0].key();
    int mods = m_hotkey[0].keyboardModifiers();

    UINT winMods = 0;
    if (mods & Qt::ControlModifier) winMods |= MOD_CONTROL;
    if (mods & Qt::AltModifier) winMods |= MOD_ALT;
    if (mods & Qt::ShiftModifier) winMods |= MOD_SHIFT;
    if (mods & Qt::MetaModifier) winMods |= MOD_WIN;

    UINT vk = 0;
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        vk = 'A' + (key - Qt::Key_A);
    } else if (key >= Qt::Key_F1 && key <= Qt::Key_F24) {
        vk = VK_F1 + (key - Qt::Key_F1);
    } else if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        vk = '0' + (key - Qt::Key_0);
    } else if (key == Qt::Key_Space) {
        vk = VK_SPACE;
    }

    if (vk != 0) {
        RegisterHotKey(m_hotkeyHwnd, HOTKEY_ID, winMods, vk);
    }
#endif
}

void MainWindow::unregisterGlobalHotkey()
{
#ifdef Q_OS_WIN
    if (m_hotkeyHwnd) {
        UnregisterHotKey(m_hotkeyHwnd, HOTKEY_ID);
    }
#endif
}

void MainWindow::createHotkeyWindow()
{
#ifdef Q_OS_WIN
    if (m_hotkeyHwnd) return;

    HINSTANCE hInstance = GetModuleHandle(nullptr);
    static bool registered = false;
    if (!registered) {
        WNDCLASSEX wc = {};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.lpfnWndProc = hotkeyWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"FileManage_HotkeyWindow";
        RegisterClassEx(&wc);
        registered = true;
    }

    m_hotkeyHwnd = CreateWindowEx(
        0, L"FileManage_HotkeyWindow", L"", 0,
        0, 0, 0, 0,
        HWND_MESSAGE, nullptr, hInstance, this);
#endif
}

void MainWindow::destroyHotkeyWindow()
{
#ifdef Q_OS_WIN
    if (m_hotkeyHwnd) {
        DestroyWindow(m_hotkeyHwnd);
        m_hotkeyHwnd = nullptr;
    }
#endif
}

LRESULT CALLBACK MainWindow::hotkeyWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_CREATE) {
        CREATESTRUCT *cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return 0;
    }

    if (msg == WM_HOTKEY && wParam == HOTKEY_ID) {
        MainWindow *self = reinterpret_cast<MainWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        if (self) {
            QMetaObject::invokeMethod(self, "toggleWindowVisibility", Qt::QueuedConnection);
        }
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void MainWindow::toggleWindowVisibility()
{
    if (isVisible() && !isMinimized()) {
        hide();
    } else {
        onShowWindow();
    }
}

LRESULT CALLBACK MainWindow::mouseHookProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && wParam == WM_MBUTTONDOWN) {
        MSLLHOOKSTRUCT *pMouseStruct = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);
        if (pMouseStruct) {
            HWND hwnd = WindowFromPoint(pMouseStruct->pt);
            // 只在非窗口区域（桌面/任务栏）点击中键时触发
            if (!hwnd || GetClassLongPtr(hwnd, GCW_ATOM) == 0) {
                QMetaObject::invokeMethod(QApplication::instance(), []() {
                    for (QWidget *w : QApplication::topLevelWidgets()) {
                        if (MainWindow *mw = qobject_cast<MainWindow*>(w)) {
                            mw->toggleWindowVisibility();
                            break;
                        }
                    }
                }, Qt::QueuedConnection);
            }
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

void MainWindow::installMouseHook()
{
#ifdef Q_OS_WIN
    if (m_mouseHook) return;
    m_mouseHook = SetWindowsHookEx(WH_MOUSE_LL, mouseHookProc, GetModuleHandle(nullptr), 0);
#endif
}

void MainWindow::removeMouseHook()
{
#ifdef Q_OS_WIN
    if (m_mouseHook) {
        UnhookWindowsHookEx(m_mouseHook);
        m_mouseHook = nullptr;
    }
#endif
}

void MainWindow::onMouseMiddleButtonChanged(bool enable)
{
    m_mouseMiddleButton = enable;
    if (enable) {
        installMouseHook();
    } else {
        removeMouseHook();
    }
}

void MainWindow::onThemeChanged(int theme)
{
    StyleManager::instance().applyTheme(static_cast<StyleManager::Theme>(theme));
}

void MainWindow::onHotkeyChanged(const QKeySequence &keySequence)
{
    m_hotkey = keySequence;
    registerGlobalHotkey();
}

void MainWindow::onMinimizeToTrayChanged(bool minimize)
{
    m_minimizeToTray = minimize;
    SettingsManager::instance().saveMinimizeToTray(minimize);
}

void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        onShowWindow();
    }
}

void MainWindow::onShowWindow()
{
    showNormal();
    activateWindow();
    raise();
}

void MainWindow::onTrayQuit()
{
    m_minimizeToTray = false;

    QStringList paths = m_tabWidget->allTabPaths();
    int currentIndex = m_tabWidget->currentIndex();
    QList<int> lockedIndices = m_tabWidget->lockedTabIndices();
    QList<int> splitModes = m_tabWidget->tabSplitModes();
    QStringList secondaryPaths = m_tabWidget->allTabSplitPaths();
    QStringList thirdPaths = m_tabWidget->allTabThirdPaths();
    QStringList fourthPaths = m_tabWidget->allTabFourthPaths();
    QList<int> tabTypes = m_tabWidget->tabTypes();
    QStringList noteContents = m_tabWidget->allNoteContents();
    SettingsManager::instance().saveTabs(paths, currentIndex);
    SettingsManager::instance().saveLockedTabs(lockedIndices);
    SettingsManager::instance().saveSplitModes(splitModes);
    SettingsManager::instance().saveSecondaryPaths(secondaryPaths);
    SettingsManager::instance().saveThirdPaths(thirdPaths);
    SettingsManager::instance().saveFourthPaths(fourthPaths);
    SettingsManager::instance().saveTabTypes(tabTypes);
    SettingsManager::instance().saveNoteContents(noteContents);

    if (m_appLauncher) {
        QList<AppShortcut> shortcuts = m_appLauncher->shortcuts();
        SettingsManager::instance().saveAppShortcuts(shortcuts);
    }

    QApplication::quit();
}
