#pragma once

#include <QTabWidget>
#include <QMenu>

class FileBrowserWidget;

class TabWidget : public QTabWidget
{
    Q_OBJECT

public:
    explicit TabWidget(QWidget *parent = nullptr);

    FileBrowserWidget* currentBrowser() const;
    void addNewTab(const QString &path = QString());
    void closeCurrentTab();

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void onNewTabTriggered();
    void onTabCloseRequested(int index);
    void onCurrentChanged(int index);
    void onBrowserPathChanged(const QString &path);

private:
    void setupTabBar();
    void updateTabTitle(int index, const QString &path);

    QMenu *m_contextMenu = nullptr;
};
