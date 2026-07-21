#pragma once

#include <QTabWidget>
#include <QMenu>
#include <QStringList>
#include <QHash>
#include <QSet>

class FileBrowserWidget;
class SplitViewContainer;
class NoteEditorWidget;

class TabWidget : public QTabWidget
{
    Q_OBJECT

public:
    enum TabType {
        BrowserTab,
        NoteTab
    };

    explicit TabWidget(QWidget *parent = nullptr);

    FileBrowserWidget* currentBrowser() const;
    SplitViewContainer* currentContainer() const;
    SplitViewContainer* containerAt(int index) const;
    NoteEditorWidget* noteAt(int index) const;

    void addNewTab(const QString &path = QString());
    void addNoteTab(const QString &content = QString());
    void closeCurrentTab();

    QStringList allTabPaths() const;
    QStringList allTabSplitPaths() const;
    QStringList allTabThirdPaths() const;
    QStringList allTabFourthPaths() const;
    QList<int> tabSplitModes() const;
    QList<int> lockedTabIndices() const;
    QList<int> tabTypes() const;
    QStringList allNoteContents() const;
    void restoreTabs(const QStringList &paths, int currentIndex,
                     const QList<int> &lockedIndices = QList<int>(),
                     const QList<int> &splitModes = QList<int>(),
                     const QStringList &secondaryPaths = QStringList(),
                     const QStringList &thirdPaths = QStringList(),
                     const QStringList &fourthPaths = QStringList(),
                     const QList<int> &tabTypes = QList<int>(),
                     const QStringList &noteContents = QStringList());

    TabType tabTypeAt(int index) const;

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
    void updateTabTypeIndices(int from, int to);
    void removeIndexMappings(int removedIndex);

    QMenu *m_contextMenu = nullptr;
    QSet<int> m_lockedTabs;
    QHash<int, QString> m_customTabTitles;
    QHash<int, TabType> m_tabTypes;
    int m_contextTabIndex = -1;
};
