#pragma once

#include <QTabWidget>
#include <QMenu>
#include <QStringList>
#include <QHash>
#include <QSet>

class FileBrowserWidget;

class TabWidget : public QTabWidget
{
    Q_OBJECT

public:
    explicit TabWidget(QWidget *parent = nullptr);

    FileBrowserWidget* currentBrowser() const;
    void addNewTab(const QString &path = QString());
    void closeCurrentTab();

    QStringList allTabPaths() const;
    QList<int> lockedTabIndices() const;
    void restoreTabs(const QStringList &paths, int currentIndex, const QList<int> &lockedIndices = QList<int>());

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void onNewTabTriggered();
    void onTabCloseRequested(int index);
    void onCurrentChanged(int index);
    void onBrowserPathChanged(const QString &path);
    void onLockTab();
    void onUnlockTab();
    void onRenameTab();
    void onTabMoved(int from, int to);

private:
    void setupTabBar();
    void updateTabTitle(int index, const QString &path);
    void setTabLocked(int index, bool locked);
    bool isTabLocked(int index) const;
    void setTabCustomTitle(int index, const QString &title);
    void showContextMenu(const QPoint &pos, int tabIndex);
    void updateLockedTabIndices(int from, int to);
    void updateCustomTitleIndices(int from, int to);
    void removeIndexMappings(int removedIndex);

    QMenu *m_contextMenu = nullptr;
    QSet<int> m_lockedTabs;
    QHash<int, QString> m_customTabTitles;
    int m_contextTabIndex = -1;
};
