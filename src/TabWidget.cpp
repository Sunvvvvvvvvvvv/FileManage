#include "TabWidget.h"
#include "FileBrowserWidget.h"
#include "SplitViewContainer.h"
#include "NoteEditorWidget.h"
#include <QMouseEvent>
#include <QTabBar>
#include <QDir>
#include <QMenu>
#include <QToolButton>
#include <QInputDialog>

TabWidget::TabWidget(QWidget *parent)
    : QTabWidget(parent)
{
    setTabsClosable(true);
    setMovable(true);
    setDocumentMode(true);

    connect(this, &QTabWidget::tabCloseRequested, this, &TabWidget::onTabCloseRequested);
    connect(this, &QTabWidget::currentChanged, this, &TabWidget::onCurrentChanged);
    connect(tabBar(), &QTabBar::tabMoved, this, &TabWidget::onTabMoved);

    // 在标签栏右侧添加"+"按钮
    auto *addBtn = new QToolButton(this);
    addBtn->setText(QStringLiteral("+"));
    addBtn->setToolTip(QStringLiteral("新建标签页"));
    addBtn->setAutoRaise(true);
    connect(addBtn, &QToolButton::clicked, this, &TabWidget::onNewTabTriggered);
    setCornerWidget(addBtn, Qt::TopRightCorner);
}

FileBrowserWidget* TabWidget::currentBrowser() const
{
    SplitViewContainer *container = currentContainer();
    return container ? container->focusedBrowser() : nullptr;
}

SplitViewContainer* TabWidget::currentContainer() const
{
    return qobject_cast<SplitViewContainer*>(currentWidget());
}

SplitViewContainer* TabWidget::containerAt(int index) const
{
    return qobject_cast<SplitViewContainer*>(widget(index));
}

void TabWidget::addNewTab(const QString &path)
{
    QString targetPath = path;
    if (targetPath.isEmpty()) {
        FileBrowserWidget *current = currentBrowser();
        targetPath = current ? current->currentPath() : QDir::homePath();
    }

    auto *container = new SplitViewContainer(targetPath, this);
    connect(container, &SplitViewContainer::pathChanged, this, &TabWidget::onBrowserPathChanged);
    connect(container, &SplitViewContainer::openNewTabRequested, this, &TabWidget::addNewTab);

    int index = addTab(container, QStringLiteral("浏览"));
    m_tabTypes.insert(index, BrowserTab);
    setCurrentIndex(index);
    updateTabTitle(index, targetPath);
}

void TabWidget::addNoteTab(const QString &content)
{
    auto *editor = new NoteEditorWidget(this);
    if (!content.isEmpty()) {
        editor->setContent(content);
    }

    int index = addTab(editor, QStringLiteral("📝 便签"));
    m_tabTypes.insert(index, NoteTab);
    setCurrentIndex(index);
}

void TabWidget::onNewTabTriggered()
{
    addNewTab();
}

void TabWidget::closeCurrentTab()
{
    int index = currentIndex();
    if (index >= 0) {
        onTabCloseRequested(index);
    }
}

void TabWidget::onTabCloseRequested(int index)
{
    if (isTabLocked(index)) {
        return;
    }

    if (count() <= 1) {
        // Don't close the last tab, just reset it
        QWidget *w = widget(index);
        auto *container = qobject_cast<SplitViewContainer*>(w);
        if (container) {
            container->unsplit();
            container->primaryBrowser()->setPath(QDir::homePath());
        }
        return;
    }

    QWidget *w = widget(index);
    removeTab(index);
    removeIndexMappings(index);
    if (w) {
        w->deleteLater();
    }
}

void TabWidget::onCurrentChanged(int index)
{
    if (index < 0) return;

    SplitViewContainer *container = containerAt(index);
    if (container && container->focusedBrowser()) {
        emit container->pathChanged(container->focusedBrowser()->currentPath());
    }
}

void TabWidget::onBrowserPathChanged(const QString &path)
{
    // sender 是 SplitViewContainer
    auto *container = qobject_cast<SplitViewContainer*>(sender());
    if (!container) return;

    int index = indexOf(container);
    if (index >= 0) {
        updateTabTitle(index, path);
    }
}

void TabWidget::onLockTab()
{
    if (m_contextTabIndex >= 0 && m_contextTabIndex < count()) {
        setTabLocked(m_contextTabIndex, true);
    }
}

void TabWidget::onUnlockTab()
{
    if (m_contextTabIndex >= 0 && m_contextTabIndex < count()) {
        setTabLocked(m_contextTabIndex, false);
    }
}

void TabWidget::onRenameTab()
{
    if (m_contextTabIndex < 0 || m_contextTabIndex >= count()) return;

    QString currentTitle = m_customTabTitles.value(m_contextTabIndex, QString());
    if (currentTitle.isEmpty()) {
        currentTitle = tabText(m_contextTabIndex);
        if (currentTitle.startsWith(QStringLiteral("🔒 "))) {
            currentTitle = currentTitle.mid(3);
        }
        if (currentTitle.startsWith(QStringLiteral("📝 "))) {
            currentTitle = currentTitle.mid(3);
        }
    }

    bool ok = false;
    QString newTitle = QInputDialog::getText(this, QStringLiteral("重命名标签"),
        QStringLiteral("标签名称:"), QLineEdit::Normal, currentTitle, &ok);

    if (ok && !newTitle.isEmpty()) {
        setTabCustomTitle(m_contextTabIndex, newTitle);
    }
}

void TabWidget::onTabMoved(int from, int to)
{
    updateLockedTabIndices(from, to);
    updateCustomTitleIndices(from, to);
    updateTabTypeIndices(from, to);
}

void TabWidget::updateLockedTabIndices(int from, int to)
{
    if (from == to) return;

    QSet<int> newLocked;
    for (int idx : m_lockedTabs) {
        if (idx == from) {
            newLocked.insert(to);
        } else if (from < to && idx > from && idx <= to) {
            newLocked.insert(idx - 1);
        } else if (from > to && idx >= to && idx < from) {
            newLocked.insert(idx + 1);
        } else {
            newLocked.insert(idx);
        }
    }
    m_lockedTabs = newLocked;
}

void TabWidget::updateCustomTitleIndices(int from, int to)
{
    if (from == to) return;

    QHash<int, QString> newTitles;
    for (auto it = m_customTabTitles.begin(); it != m_customTabTitles.end(); ++it) {
        int idx = it.key();
        if (idx == from) {
            newTitles.insert(to, it.value());
        } else if (from < to && idx > from && idx <= to) {
            newTitles.insert(idx - 1, it.value());
        } else if (from > to && idx >= to && idx < from) {
            newTitles.insert(idx + 1, it.value());
        } else {
            newTitles.insert(idx, it.value());
        }
    }
    m_customTabTitles = newTitles;
}

void TabWidget::updateTabTypeIndices(int from, int to)
{
    if (from == to) return;

    QHash<int, TabType> newTypes;
    for (auto it = m_tabTypes.begin(); it != m_tabTypes.end(); ++it) {
        int idx = it.key();
        if (idx == from) {
            newTypes.insert(to, it.value());
        } else if (from < to && idx > from && idx <= to) {
            newTypes.insert(idx - 1, it.value());
        } else if (from > to && idx >= to && idx < from) {
            newTypes.insert(idx + 1, it.value());
        } else {
            newTypes.insert(idx, it.value());
        }
    }
    m_tabTypes = newTypes;
}

void TabWidget::removeIndexMappings(int removedIndex)
{
    QSet<int> newLocked;
    for (int idx : m_lockedTabs) {
        if (idx < removedIndex) {
            newLocked.insert(idx);
        } else if (idx > removedIndex) {
            newLocked.insert(idx - 1);
        }
    }
    m_lockedTabs = newLocked;

    QHash<int, QString> newTitles;
    for (auto it = m_customTabTitles.begin(); it != m_customTabTitles.end(); ++it) {
        int idx = it.key();
        if (idx < removedIndex) {
            newTitles.insert(idx, it.value());
        } else if (idx > removedIndex) {
            newTitles.insert(idx - 1, it.value());
        }
    }
    m_customTabTitles = newTitles;

    QHash<int, TabType> newTypes;
    for (auto it = m_tabTypes.begin(); it != m_tabTypes.end(); ++it) {
        int idx = it.key();
        if (idx < removedIndex) {
            newTypes.insert(idx, it.value());
        } else if (idx > removedIndex) {
            newTypes.insert(idx - 1, it.value());
        }
    }
    m_tabTypes = newTypes;
}

void TabWidget::updateTabTitle(int index, const QString &path)
{
    QString title;
    if (m_customTabTitles.contains(index)) {
        title = m_customTabTitles.value(index);
    } else {
        QDir dir(path);
        title = dir.dirName();
        if (title.isEmpty()) {
            title = path;
        }
    }

    SplitViewContainer *container = containerAt(index);
    if (container && container->splitMode() != SplitViewContainer::NoSplit) {
        title += QStringLiteral(" | ⧉");
    }

    if (isTabLocked(index)) {
        title = QStringLiteral("🔒 ") + title;
    }
    setTabText(index, title);
    setTabToolTip(index, path);
}

void TabWidget::contextMenuEvent(QContextMenuEvent *event)
{
    int tabIndex = tabBar()->tabAt(event->pos());
    if (tabIndex >= 0) {
        showContextMenu(event->globalPos(), tabIndex);
    } else {
        QMenu menu(this);
        menu.addAction(QStringLiteral("新建标签页"), this, &TabWidget::onNewTabTriggered);
        menu.addAction(QStringLiteral("新建便签"), this, [this]() { addNoteTab(); });
        menu.exec(event->globalPos());
    }
}

void TabWidget::showContextMenu(const QPoint &pos, int tabIndex)
{
    m_contextTabIndex = tabIndex;

    QMenu menu(this);

    menu.addAction(QStringLiteral("重命名标签"), this, &TabWidget::onRenameTab);
    menu.addSeparator();

    if (isTabLocked(tabIndex)) {
        menu.addAction(QStringLiteral("解锁标签"), this, &TabWidget::onUnlockTab);
    } else {
        menu.addAction(QStringLiteral("锁定标签"), this, &TabWidget::onLockTab);
    }

    menu.addSeparator();

    // 分屏菜单
    SplitViewContainer *container = containerAt(tabIndex);
    if (container) {
        QMenu *splitMenu = menu.addMenu(QStringLiteral("分屏"));

        SplitViewContainer::SplitMode currentMode = container->splitMode();

        QAction *actNoSplit = splitMenu->addAction(QStringLiteral("不分屏"));
        actNoSplit->setCheckable(true);
        actNoSplit->setChecked(currentMode == SplitViewContainer::NoSplit);
        connect(actNoSplit, &QAction::triggered, this, [container]() {
            container->unsplit();
        });

        QAction *actHorizontal = splitMenu->addAction(QStringLiteral("左右分屏"));
        actHorizontal->setCheckable(true);
        actHorizontal->setChecked(currentMode == SplitViewContainer::HorizontalSplit);
        connect(actHorizontal, &QAction::triggered, this, [container]() {
            container->splitHorizontal();
        });

        QAction *actVertical = splitMenu->addAction(QStringLiteral("上下分屏"));
        actVertical->setCheckable(true);
        actVertical->setChecked(currentMode == SplitViewContainer::VerticalSplit);
        connect(actVertical, &QAction::triggered, this, [container]() {
            container->splitVertical();
        });

        QAction *actQuarter = splitMenu->addAction(QStringLiteral("四分屏"));
        actQuarter->setCheckable(true);
        actQuarter->setChecked(currentMode == SplitViewContainer::QuarterSplit);
        connect(actQuarter, &QAction::triggered, this, [container]() {
            container->splitQuarter();
        });
    }

    menu.exec(pos);
}

void TabWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton) {
        int tabIndex = tabBar()->tabAt(event->pos());
        if (tabIndex >= 0 && !isTabLocked(tabIndex)) {
            onTabCloseRequested(tabIndex);
            return;
        }
    }
    QTabWidget::mouseReleaseEvent(event);
}

void TabWidget::setTabLocked(int index, bool locked)
{
    if (index < 0 || index >= count()) return;

    if (locked) {
        m_lockedTabs.insert(index);
        QWidget *oldBtn = tabBar()->tabButton(index, QTabBar::RightSide);
        if (oldBtn) {
            oldBtn->setVisible(false);
        }
    } else {
        m_lockedTabs.remove(index);
        QWidget *oldBtn = tabBar()->tabButton(index, QTabBar::RightSide);
        if (oldBtn) {
            oldBtn->setVisible(true);
        }
    }

    SplitViewContainer *container = containerAt(index);
    if (container && container->focusedBrowser()) {
        updateTabTitle(index, container->focusedBrowser()->currentPath());
    }
}

void TabWidget::setTabCustomTitle(int index, const QString &title)
{
    if (index < 0 || index >= count()) return;

    m_customTabTitles.insert(index, title);

    SplitViewContainer *container = containerAt(index);
    if (container && container->focusedBrowser()) {
        updateTabTitle(index, container->focusedBrowser()->currentPath());
    }
}

bool TabWidget::isTabLocked(int index) const
{
    return m_lockedTabs.contains(index);
}

QStringList TabWidget::allTabPaths() const
{
    QStringList paths;
    for (int i = 0; i < count(); ++i) {
        SplitViewContainer *container = containerAt(i);
        if (container) {
            paths.append(container->primaryBrowser()->currentPath());
        }
    }
    return paths;
}

QStringList TabWidget::allTabSplitPaths() const
{
    QStringList paths;
    for (int i = 0; i < count(); ++i) {
        SplitViewContainer *container = containerAt(i);
        if (container && container->secondaryBrowser()
            && container->splitMode() != SplitViewContainer::NoSplit) {
            paths.append(container->secondaryBrowser()->currentPath());
        } else {
            paths.append(QString());
        }
    }
    return paths;
}

QStringList TabWidget::allTabThirdPaths() const
{
    QStringList paths;
    for (int i = 0; i < count(); ++i) {
        SplitViewContainer *container = containerAt(i);
        if (container && container->thirdBrowser()
            && container->splitMode() == SplitViewContainer::QuarterSplit) {
            paths.append(container->thirdBrowser()->currentPath());
        } else {
            paths.append(QString());
        }
    }
    return paths;
}

QStringList TabWidget::allTabFourthPaths() const
{
    QStringList paths;
    for (int i = 0; i < count(); ++i) {
        SplitViewContainer *container = containerAt(i);
        if (container && container->fourthBrowser()
            && container->splitMode() == SplitViewContainer::QuarterSplit) {
            paths.append(container->fourthBrowser()->currentPath());
        } else {
            paths.append(QString());
        }
    }
    return paths;
}

QList<int> TabWidget::tabSplitModes() const
{
    QList<int> modes;
    for (int i = 0; i < count(); ++i) {
        SplitViewContainer *container = containerAt(i);
        if (container) {
            modes.append(static_cast<int>(container->splitMode()));
        }
    }
    return modes;
}

QList<int> TabWidget::lockedTabIndices() const
{
    QList<int> list;
    for (int idx : m_lockedTabs) {
        list.append(idx);
    }
    return list;
}

QList<int> TabWidget::tabTypes() const
{
    QList<int> types;
    for (int i = 0; i < count(); ++i) {
        types.append(static_cast<int>(tabTypeAt(i)));
    }
    return types;
}

QStringList TabWidget::allNoteContents() const
{
    QStringList contents;
    for (int i = 0; i < count(); ++i) {
        NoteEditorWidget *note = noteAt(i);
        if (note) {
            contents.append(note->content());
        } else {
            contents.append(QString());
        }
    }
    return contents;
}

TabWidget::TabType TabWidget::tabTypeAt(int index) const
{
    if (m_tabTypes.contains(index)) {
        return m_tabTypes.value(index);
    }
    return BrowserTab;
}

NoteEditorWidget* TabWidget::noteAt(int index) const
{
    return qobject_cast<NoteEditorWidget*>(widget(index));
}

void TabWidget::restoreTabs(const QStringList &paths, int currentIndex,
                             const QList<int> &lockedIndices,
                             const QList<int> &splitModes,
                             const QStringList &secondaryPaths,
                             const QStringList &thirdPaths,
                             const QStringList &fourthPaths,
                             const QList<int> &tabTypes,
                             const QStringList &noteContents)
{
    m_lockedTabs.clear();
    m_customTabTitles.clear();
    m_tabTypes.clear();

    while (count() > 0) {
        QWidget *w = widget(0);
        removeTab(0);
        if (w) {
            w->deleteLater();
        }
    }

    for (int i = 0; i < paths.size(); ++i) {
        int type = BrowserTab;
        if (i < tabTypes.size()) {
            type = tabTypes[i];
        }

        if (type == NoteTab) {
            QString content;
            if (i < noteContents.size()) {
                content = noteContents[i];
            }
            addNoteTab(content);
        } else {
            addNewTab(paths[i]);

            // 恢复分屏状态
            if (i < splitModes.size()) {
                int mode = splitModes[i];
                if (mode != SplitViewContainer::NoSplit) {
                    QString secPath = (i < secondaryPaths.size()) ? secondaryPaths[i] : QString();
                    QString thirdPath = (i < thirdPaths.size()) ? thirdPaths[i] : QString();
                    QString fourthPath = (i < fourthPaths.size()) ? fourthPaths[i] : QString();
                    SplitViewContainer *container = containerAt(count() - 1);
                    if (container) {
                        container->setSplitMode(static_cast<SplitViewContainer::SplitMode>(mode),
                                                secPath, thirdPath, fourthPath);
                    }
                }
            }
        }
    }

    // 应用锁定状态
    for (int idx : lockedIndices) {
        if (idx >= 0 && idx < count()) {
            setTabLocked(idx, true);
        }
    }

    if (currentIndex >= 0 && currentIndex < count()) {
        setCurrentIndex(currentIndex);
    }
}
