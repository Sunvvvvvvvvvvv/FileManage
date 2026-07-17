#include "FileBrowserWidget.h"
#include "SettingsManager.h"
#include <QVBoxLayout>
#include <QToolButton>
#include <QAction>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QDesktopServices>
#include <QDir>
#include <QProcess>

FileBrowserWidget::FileBrowserWidget(const QString &path, QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    setPath(path.isEmpty() ? QDir::homePath() : path);
    
    // 应用显示隐藏文件设置
    bool showHidden = SettingsManager::instance().loadShowHiddenFiles();
    m_fileList->setShowHiddenFiles(showHidden);
}

void FileBrowserWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    createToolBar();
    layout->addWidget(m_toolBar);

    m_fileList = new FileListView(this);
    connect(m_fileList, &FileListView::pathChanged, this, &FileBrowserWidget::onPathChanged);
    connect(m_fileList, &FileListView::contextMenuRequested, this, &FileBrowserWidget::onContextMenuRequested);
    connect(m_fileList, &FileListView::selectionChanged, this, [this]() {
        emit pathChanged(m_fileList->currentPath());
    });

    layout->addWidget(m_fileList);
    setLayout(layout);
}

void FileBrowserWidget::createToolBar()
{
    m_toolBar = new QToolBar(this);
    m_toolBar->setMovable(false);
    m_toolBar->setIconSize(QSize(20, 20));

    // Back button
    auto *backBtn = new QToolButton(this);
    backBtn->setText(QStringLiteral("←"));
    backBtn->setToolTip(QStringLiteral("后退"));
    connect(backBtn, &QToolButton::clicked, this, &FileBrowserWidget::navigateBack);
    m_toolBar->addWidget(backBtn);

    // Forward button
    auto *forwardBtn = new QToolButton(this);
    forwardBtn->setText(QStringLiteral("→"));
    forwardBtn->setToolTip(QStringLiteral("前进"));
    connect(forwardBtn, &QToolButton::clicked, this, &FileBrowserWidget::navigateForward);
    m_toolBar->addWidget(forwardBtn);

    // Up button
    auto *upBtn = new QToolButton(this);
    upBtn->setText(QStringLiteral("↑"));
    upBtn->setToolTip(QStringLiteral("向上一级"));
    connect(upBtn, &QToolButton::clicked, this, &FileBrowserWidget::navigateUp);
    m_toolBar->addWidget(upBtn);

    // Refresh button
    auto *refreshBtn = new QToolButton(this);
    refreshBtn->setText(QStringLiteral("↻"));
    refreshBtn->setToolTip(QStringLiteral("刷新"));
    connect(refreshBtn, &QToolButton::clicked, this, &FileBrowserWidget::refresh);
    m_toolBar->addWidget(refreshBtn);

    m_toolBar->addSeparator();

    // Path edit
    m_pathEdit = new PathEdit(this);
    connect(m_pathEdit, &PathEdit::pathActivated, this, &FileBrowserWidget::onPathActivated);
    m_toolBar->addWidget(m_pathEdit);

    m_toolBar->addSeparator();

    // View mode selector
    m_viewSelector = new QComboBox(this);
    m_viewSelector->addItem(QStringLiteral("图标"), static_cast<int>(FileListView::IconMode));
    m_viewSelector->addItem(QStringLiteral("列表"), static_cast<int>(FileListView::ListMode));
    m_viewSelector->addItem(QStringLiteral("详情"), static_cast<int>(FileListView::DetailMode));
    m_viewSelector->setCurrentIndex(0);
    connect(m_viewSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &FileBrowserWidget::onViewModeChanged);
    m_toolBar->addWidget(m_viewSelector);
}

QString FileBrowserWidget::currentPath() const
{
    return m_fileList->currentPath();
}

void FileBrowserWidget::setPath(const QString &path)
{
    if (m_navigating) return;

    m_navigating = true;

    // Add to history
    if (m_historyIndex < 0 || m_history[m_historyIndex] != path) {
        // Remove forward history when navigating to new path
        while (m_history.size() > m_historyIndex + 1) {
            m_history.removeLast();
        }
        m_history.append(path);
        m_historyIndex++;
    }

    m_fileList->setRootPath(path);
    m_pathEdit->setPath(path);

    m_navigating = false;
}

void FileBrowserWidget::setViewMode(FileListView::ViewMode mode)
{
    m_fileList->setViewMode(mode);
    int index = static_cast<int>(mode);
    if (m_viewSelector->currentIndex() != index) {
        m_viewSelector->setCurrentIndex(index);
    }
}

void FileBrowserWidget::setShowHiddenFiles(bool show)
{
    m_fileList->setShowHiddenFiles(show);
}

bool FileBrowserWidget::showHiddenFiles() const
{
    return m_fileList->showHiddenFiles();
}

QList<QFileInfo> FileBrowserWidget::selectedFiles() const
{
    return m_fileList->selectedFiles();
}

void FileBrowserWidget::onPathActivated(const QString &path)
{
    setPath(path);
}

void FileBrowserWidget::onPathChanged(const QString &path)
{
    if (!m_navigating) {
        // 用户通过双击等方式导航，需要更新历史记录
        setPath(path);
    } else {
        m_pathEdit->setPath(path);
        emit pathChanged(path);
    }
}

void FileBrowserWidget::onViewModeChanged(int index)
{
    FileListView::ViewMode mode = static_cast<FileListView::ViewMode>(
        m_viewSelector->itemData(index).toInt());
    m_fileList->setViewMode(mode);
}

void FileBrowserWidget::onContextMenuRequested(const QPoint &pos, const QList<QFileInfo> &files)
{
    QMenu menu(this);

    if (!files.isEmpty()) {
        menu.addAction(QStringLiteral("打开"), this, [this, files]() {
            for (const QFileInfo &file : files) {
                if (file.isDir()) {
                    emit openNewTabRequested(file.absoluteFilePath());
                } else {
                    QDesktopServices::openUrl(QUrl::fromLocalFile(file.absoluteFilePath()));
                }
            }
        });

        bool hasFiles = false;
        for (const QFileInfo &file : files) {
            if (file.isFile()) {
                hasFiles = true;
                break;
            }
        }
        if (hasFiles) {
            menu.addAction(QStringLiteral("打开方式"), this, [this, files]() {
                for (const QFileInfo &file : files) {
                    if (file.isFile()) {
                        QString cmd = QStringLiteral("rundll32.exe shell32.dll,OpenWith_RunDLL \"%1\"").arg(file.absoluteFilePath());
                        QProcess::startDetached(cmd);
                    }
                }
            });
        }

        menu.addAction(QStringLiteral("在新标签页中打开"), this, [this, files]() {
            for (const QFileInfo &file : files) {
                if (file.isDir()) {
                    emit openNewTabRequested(file.absoluteFilePath());
                }
            }
        });
        menu.addSeparator();
        menu.addAction(QStringLiteral("复制"));
        menu.addAction(QStringLiteral("剪切"));
        menu.addAction(QStringLiteral("删除"));
        menu.addAction(QStringLiteral("重命名"));
    } else {
        menu.addAction(QStringLiteral("新建文件夹"));
        menu.addAction(QStringLiteral("粘贴"));
        menu.addSeparator();
        menu.addAction(QStringLiteral("刷新"), this, &FileBrowserWidget::refresh);
    }

    menu.exec(pos);
}

void FileBrowserWidget::navigateUp()
{
    QDir dir(currentPath());
    if (dir.cdUp()) {
        setPath(dir.absolutePath());
    }
}

void FileBrowserWidget::navigateBack()
{
    if (m_historyIndex > 0) {
        m_historyIndex--;
        m_navigating = true;
        QString path = m_history[m_historyIndex];
        m_fileList->setRootPath(path);
        m_pathEdit->setPath(path);
        m_navigating = false;
    }
}

void FileBrowserWidget::navigateForward()
{
    if (m_historyIndex < m_history.size() - 1) {
        m_historyIndex++;
        m_navigating = true;
        QString path = m_history[m_historyIndex];
        m_fileList->setRootPath(path);
        m_pathEdit->setPath(path);
        m_navigating = false;
    }
}

void FileBrowserWidget::refresh()
{
    QString path = currentPath();
    m_fileList->setRootPath(QString()); // Reset
    m_fileList->setRootPath(path);
}

void FileBrowserWidget::setIconSize(int size)
{
    m_fileList->setIconSize(size);
}
