#pragma once

#include <QMainWindow>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QActionGroup>
#include <QLabel>
#include "TabWidget.h"
#include "FileOperationManager.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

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

    void onAbout();

private:
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void createActions();
    void updateActions();

    TabWidget *m_tabWidget = nullptr;
    FileOperationManager *m_fileOpManager = nullptr;

    // File actions
    QAction *m_actNewTab = nullptr;
    QAction *m_actCloseTab = nullptr;
    QAction *m_actExit = nullptr;

    // Edit actions
    QAction *m_actCopy = nullptr;
    QAction *m_actPaste = nullptr;
    QAction *m_actCut = nullptr;
    QAction *m_actDelete = nullptr;
    QAction *m_actRename = nullptr;
    QAction *m_actNewFolder = nullptr;

    // View actions
    QActionGroup *m_viewGroup = nullptr;
    QAction *m_actIconView = nullptr;
    QAction *m_actListView = nullptr;
    QAction *m_actDetailView = nullptr;

    // Status bar info
    QLabel *m_statusLabel = nullptr;
};
