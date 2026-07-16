#include "FileListView.h"
#include <QVBoxLayout>
#include <QHeaderView>
#include <QMouseEvent>
#include <QApplication>
#include <QDesktopServices>

FileListView::FileListView(QWidget *parent)
    : QWidget(parent)
{
    setupViews();
}

void FileListView::setupViews()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_model = new QFileSystemModel(this);
    m_model->setReadOnly(false);
    m_model->setResolveSymlinks(true);
    m_model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);

    m_stack = new QStackedWidget(this);

    // Icon view
    m_iconView = new QListView(this);
    m_iconView->setViewMode(QListView::IconMode);
    m_iconView->setIconSize(QSize(64, 64));
    m_iconView->setGridSize(QSize(100, 100));
    m_iconView->setUniformItemSizes(true);
    m_iconView->setWordWrap(true);
    m_iconView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_iconView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_iconView->setModel(m_model);
    connectView(m_iconView);
    m_stack->addWidget(m_iconView);

    // List view
    m_listView = new QListView(this);
    m_listView->setViewMode(QListView::ListMode);
    m_listView->setIconSize(QSize(24, 24));
    m_listView->setUniformItemSizes(true);
    m_listView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_listView->setModel(m_model);
    connectView(m_listView);
    m_stack->addWidget(m_listView);

    // Detail view (TreeView with columns)
    m_detailView = new QTreeView(this);
    m_detailView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_detailView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_detailView->setModel(m_model);
    m_detailView->setSortingEnabled(true);
    m_detailView->header()->setSectionsMovable(true);
    m_detailView->header()->setSectionResizeMode(QHeaderView::Interactive);
    m_detailView->header()->setStretchLastSection(true);
    connectView(m_detailView);
    m_stack->addWidget(m_detailView);

    layout->addWidget(m_stack);
    setLayout(layout);
}

void FileListView::connectView(QAbstractItemView *view)
{
    connect(view, &QAbstractItemView::activated, this, &FileListView::onActivated);
    connect(view, &QAbstractItemView::clicked, this, &FileListView::onClicked);
    connect(view, &QAbstractItemView::customContextMenuRequested, this, &FileListView::onCustomContextMenu);

    auto *selection = view->selectionModel();
    if (selection) {
        connect(selection, &QItemSelectionModel::selectionChanged, this, &FileListView::onSelectionChanged);
    }
}

void FileListView::setRootPath(const QString &path)
{
    QString targetPath = path;
    if (targetPath.isEmpty()) {
        targetPath = QDir::homePath();
    }

    m_currentPath = targetPath;
    QModelIndex index = m_model->setRootPath(targetPath);

    m_iconView->setRootIndex(index);
    m_listView->setRootIndex(index);
    m_detailView->setRootIndex(index);

    emit pathChanged(targetPath);
}

QString FileListView::currentPath() const
{
    return m_currentPath;
}

void FileListView::setViewMode(ViewMode mode)
{
    m_currentMode = mode;
    m_stack->setCurrentIndex(static_cast<int>(mode));

    // Sync selection when switching views
    QAbstractItemView *currentView = nullptr;
    switch (mode) {
    case IconMode: currentView = m_iconView; break;
    case ListMode: currentView = m_listView; break;
    case DetailMode: currentView = m_detailView; break;
    }

    if (currentView) {
        currentView->setFocus();
    }
}

QList<QFileInfo> FileListView::selectedFiles() const
{
    QList<QFileInfo> files;
    QAbstractItemView *view = nullptr;
    switch (m_currentMode) {
    case IconMode: view = m_iconView; break;
    case ListMode: view = m_listView; break;
    case DetailMode: view = m_detailView; break;
    }

    if (!view) return files;

    const QModelIndexList indexes = view->selectionModel()->selectedIndexes();
    for (const QModelIndex &index : indexes) {
        if (index.column() == 0) {
            files.append(m_model->fileInfo(index));
        }
    }
    return files;
}

QFileInfo FileListView::currentFile() const
{
    QAbstractItemView *view = nullptr;
    switch (m_currentMode) {
    case IconMode: view = m_iconView; break;
    case ListMode: view = m_listView; break;
    case DetailMode: view = m_detailView; break;
    }

    if (!view) return QFileInfo();

    QModelIndex index = view->currentIndex();
    if (index.isValid()) {
        return m_model->fileInfo(index);
    }
    return QFileInfo();
}

void FileListView::selectPath(const QString &path)
{
    QModelIndex index = m_model->index(path);
    if (!index.isValid()) return;

    QAbstractItemView *view = nullptr;
    switch (m_currentMode) {
    case IconMode: view = m_iconView; break;
    case ListMode: view = m_listView; break;
    case DetailMode: view = m_detailView; break;
    }

    if (view) {
        view->setCurrentIndex(index);
        view->scrollTo(index, QAbstractItemView::PositionAtCenter);
    }
}

void FileListView::onActivated(const QModelIndex &index)
{
    if (!index.isValid()) return;

    QFileInfo info = m_model->fileInfo(index);
    if (info.isDir()) {
        setRootPath(info.absoluteFilePath());
    } else {
        QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
    }
}

void FileListView::onClicked(const QModelIndex &index)
{
    if (!index.isValid()) return;
    emit selectionChanged();
}

void FileListView::onCustomContextMenu(const QPoint &pos)
{
    QAbstractItemView *view = qobject_cast<QAbstractItemView*>(sender());
    if (!view) return;

    QPoint globalPos = view->viewport()->mapToGlobal(pos);
    emit contextMenuRequested(globalPos, selectedFiles());
}

void FileListView::onSelectionChanged()
{
    emit selectionChanged();
}
