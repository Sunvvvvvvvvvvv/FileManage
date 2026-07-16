#pragma once

#include <QWidget>
#include <QFileSystemModel>
#include <QStackedWidget>
#include <QListView>
#include <QTableView>
#include <QTreeView>

class FileListView : public QWidget
{
    Q_OBJECT

public:
    enum ViewMode {
        IconMode,
        ListMode,
        DetailMode
    };

    explicit FileListView(QWidget *parent = nullptr);

    void setRootPath(const QString &path);
    QString currentPath() const;
    void setViewMode(ViewMode mode);
    ViewMode viewMode() const { return m_currentMode; }

    QList<QFileInfo> selectedFiles() const;
    QFileInfo currentFile() const;

    void selectPath(const QString &path);

signals:
    void pathActivated(const QString &path);
    void pathChanged(const QString &path);
    void contextMenuRequested(const QPoint &pos, const QList<QFileInfo> &files);
    void selectionChanged();

protected:
    void setupViews();
    void connectView(QAbstractItemView *view);

private slots:
    void onActivated(const QModelIndex &index);
    void onClicked(const QModelIndex &index);
    void onCustomContextMenu(const QPoint &pos);
    void onSelectionChanged();

private:
    QFileSystemModel *m_model = nullptr;
    QStackedWidget *m_stack = nullptr;
    QListView *m_iconView = nullptr;
    QListView *m_listView = nullptr;
    QTreeView *m_detailView = nullptr;
    ViewMode m_currentMode = IconMode;
    QString m_currentPath;
};
