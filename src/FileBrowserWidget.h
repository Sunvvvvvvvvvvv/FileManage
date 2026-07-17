#pragma once

#include <QWidget>
#include <QToolBar>
#include <QLineEdit>
#include <QComboBox>
#include "FileListView.h"
#include "PathEdit.h"

class FileBrowserWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FileBrowserWidget(const QString &path = QString(), QWidget *parent = nullptr);

    QString currentPath() const;
    void setPath(const QString &path);
    void setViewMode(FileListView::ViewMode mode);
    void setShowHiddenFiles(bool show);
    bool showHiddenFiles() const;
    void refresh();
    void setIconSize(int size);

    QList<QFileInfo> selectedFiles() const;

signals:
    void pathChanged(const QString &path);
    void openNewTabRequested(const QString &path);

private slots:
    void onPathActivated(const QString &path);
    void onPathChanged(const QString &path);
    void onViewModeChanged(int index);
    void onContextMenuRequested(const QPoint &pos, const QList<QFileInfo> &files);
    void navigateUp();
    void navigateBack();
    void navigateForward();

private:
    void setupUi();
    void createToolBar();

    QToolBar *m_toolBar = nullptr;
    PathEdit *m_pathEdit = nullptr;
    FileListView *m_fileList = nullptr;
    QComboBox *m_viewSelector = nullptr;

    QStringList m_history;
    int m_historyIndex = -1;
    bool m_navigating = false;
};
