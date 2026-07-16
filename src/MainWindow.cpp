#include "MainWindow.h"
#include "FileBrowserWidget.h"
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QLabel>
#include <QMessageBox>
#include <QInputDialog>
#include <QCloseEvent>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("FileManage - Qt资源管理器"));
    resize(1200, 800);

    m_fileOpManager = new FileOperationManager(this);

    createActions();
    setupMenuBar();
    setupToolBar();
    setupStatusBar();

    m_tabWidget = new TabWidget(this);
    connect(m_tabWidget, &QTabWidget::currentChanged, this, [this](int) {
        onSelectionChanged();
    });

    setCentralWidget(m_tabWidget);

    updateActions();
}

void MainWindow::createActions()
{
    // File menu
    m_actNewTab = new QAction(QStringLiteral("新建标签页"), this);
    m_actNewTab->setShortcut(QKeySequence::AddTab);
    connect(m_actNewTab, &QAction::triggered, this, &MainWindow::onNewTab);

    m_actCloseTab = new QAction(QStringLiteral("关闭标签页"), this);
    m_actCloseTab->setShortcut(QKeySequence::Close);
    connect(m_actCloseTab, &QAction::triggered, this, &MainWindow::onCloseTab);

    m_actExit = new QAction(QStringLiteral("退出"), this);
    m_actExit->setShortcut(QKeySequence::Quit);
    connect(m_actExit, &QAction::triggered, this, &MainWindow::onExit);

    // Edit menu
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

    // View menu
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
}

void MainWindow::setupMenuBar()
{
    QMenuBar *menuBar = this->menuBar();

    // File menu
    QMenu *fileMenu = menuBar->addMenu(QStringLiteral("文件(&F)"));
    fileMenu->addAction(m_actNewTab);
    fileMenu->addAction(m_actCloseTab);
    fileMenu->addSeparator();
    fileMenu->addAction(m_actExit);

    // Edit menu
    QMenu *editMenu = menuBar->addMenu(QStringLiteral("编辑(&E)"));
    editMenu->addAction(m_actCopy);
    editMenu->addAction(m_actPaste);
    editMenu->addAction(m_actCut);
    editMenu->addSeparator();
    editMenu->addAction(m_actDelete);
    editMenu->addAction(m_actRename);
    editMenu->addSeparator();
    editMenu->addAction(m_actNewFolder);

    // View menu
    QMenu *viewMenu = menuBar->addMenu(QStringLiteral("视图(&V)"));
    viewMenu->addAction(m_actIconView);
    viewMenu->addAction(m_actListView);
    viewMenu->addAction(m_actDetailView);

    // Help menu
    QMenu *helpMenu = menuBar->addMenu(QStringLiteral("帮助(&H)"));
    helpMenu->addAction(QStringLiteral("关于"), this, &MainWindow::onAbout);
}

void MainWindow::setupToolBar()
{
    QToolBar *toolBar = addToolBar(QStringLiteral("Main"));
    toolBar->setMovable(false);

    toolBar->addAction(m_actNewTab);
    toolBar->addSeparator();
    toolBar->addAction(m_actCopy);
    toolBar->addAction(m_actPaste);
    toolBar->addAction(m_actCut);
    toolBar->addAction(m_actDelete);
    toolBar->addSeparator();
    toolBar->addAction(m_actNewFolder);
}

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel(QStringLiteral("就绪"), this);
    statusBar()->addWidget(m_statusLabel);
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
    FileBrowserWidget *browser = m_tabWidget->currentBrowser();
    if (browser) {
        QList<QFileInfo> files = browser->selectedFiles();
        if (files.isEmpty()) {
            m_statusLabel->setText(QStringLiteral("就绪"));
        } else {
            m_statusLabel->setText(QStringLiteral("已选择 %1 个项目").arg(files.size()));
        }
    }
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

void MainWindow::onAbout()
{
    QMessageBox::about(this, QStringLiteral("关于 FileManage"),
        QStringLiteral("<h2>FileManage</h2>"
                      "<p>基于 Qt6 开发的 Windows 资源管理器工具</p>"
                      "<p>支持多标签页和多视图模式浏览文件夹</p>"
                      "<p>版本: 1.0</p>"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    event->accept();
}
