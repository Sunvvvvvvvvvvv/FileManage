#include "TabWidget.h"
#include "FileBrowserWidget.h"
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

    // 不在构造函数中添加初始标签页，由 MainWindow 调用 restoreTabs 来恢复
}

FileBrowserWidget* TabWidget::currentBrowser() const
{
    return qobject_cast<FileBrowserWidget*>(currentWidget());
}

void TabWidget::addNewTab(const QString &path)
{
    QString targetPath = path;
    if (targetPath.isEmpty()) {
        FileBrowserWidget *current = currentBrowser();
        targetPath = current ? current->currentPath() : QDir::homePath();
    }

    auto *browser = new FileBrowserWidget(targetPath, this);
    connect(browser, &FileBrowserWidget::pathChanged, this, &TabWidget::onBrowserPathChanged);
    connect(browser, &FileBrowserWidget::openNewTabRequested, this, &TabWidget::addNewTab);

    int index = addTab(browser, QStringLiteral("浏览"));
    setCurrentIndex(index);
    updateTabTitle(index, targetPath);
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
        auto *browser = qobject_cast<FileBrowserWidget*>(w);
        if (browser) {
            browser->setPath(QDir::homePath());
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

    QWidget *w = widget(index);
    auto *browser = qobject_cast<FileBrowserWidget*>(w);
    if (browser) {
        emit browser->pathChanged(browser->currentPath());
    }
}

void TabWidget::onBrowserPathChanged(const QString &path)
{
    FileBrowserWidget *browser = qobject_cast<FileBrowserWidget*>(sender());
    if (!browser) return;

    int index = indexOf(browser);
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

    QWidget *w = widget(m_contextTabIndex);
    auto *browser = qobject_cast<FileBrowserWidget*>(w);
    if (!browser) return;

    QString currentTitle = m_customTabTitles.value(m_contextTabIndex, QString());
    if (currentTitle.isEmpty()) {
        currentTitle = tabText(m_contextTabIndex);
        // 移除可能存在的锁定前缀
        if (currentTitle.startsWith(QStringLiteral("🔒 "))) {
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
        // 空白区域右键，显示新建标签菜单
        QMenu menu(this);
        menu.addAction(QStringLiteral("新建标签页"), this, &TabWidget::onNewTabTriggered);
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
        // 移除关闭按钮
        QWidget *oldBtn = tabBar()->tabButton(index, QTabBar::RightSide);
        if (oldBtn) {
            oldBtn->setVisible(false);
        }
    } else {
        m_lockedTabs.remove(index);
        // 恢复关闭按钮
        QWidget *oldBtn = tabBar()->tabButton(index, QTabBar::RightSide);
        if (oldBtn) {
            oldBtn->setVisible(true);
        }
    }

    // 更新标题显示锁图标
    QWidget *w = widget(index);
    auto *browser = qobject_cast<FileBrowserWidget*>(w);
    if (browser) {
        updateTabTitle(index, browser->currentPath());
    }
}

void TabWidget::setTabCustomTitle(int index, const QString &title)
{
    if (index < 0 || index >= count()) return;

    m_customTabTitles.insert(index, title);

    QWidget *w = widget(index);
    auto *browser = qobject_cast<FileBrowserWidget*>(w);
    if (browser) {
        updateTabTitle(index, browser->currentPath());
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
        QWidget *w = widget(i);
        auto *browser = qobject_cast<FileBrowserWidget*>(w);
        if (browser) {
            paths.append(browser->currentPath());
        }
    }
    return paths;
}

QList<int> TabWidget::lockedTabIndices() const
{
    QList<int> list;
    for (int idx : m_lockedTabs) {
        list.append(idx);
    }
    return list;
}

void TabWidget::restoreTabs(const QStringList &paths, int currentIndex, const QList<int> &lockedIndices)
{
    // 清空现有标签页、锁定状态和自定义标题
    m_lockedTabs.clear();
    m_customTabTitles.clear();

    while (count() > 0) {
        QWidget *w = widget(0);
        removeTab(0);
        if (w) {
            w->deleteLater();
        }
    }

    // 恢复标签页
    for (const QString &path : paths) {
        addNewTab(path);
    }

    // 应用锁定状态
    for (int idx : lockedIndices) {
        if (idx >= 0 && idx < count()) {
            setTabLocked(idx, true);
        }
    }

    // 设置当前标签页
    if (currentIndex >= 0 && currentIndex < count()) {
        setCurrentIndex(currentIndex);
    }
}