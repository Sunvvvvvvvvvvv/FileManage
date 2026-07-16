#include "TabWidget.h"
#include "FileBrowserWidget.h"
#include <QMouseEvent>
#include <QTabBar>
#include <QDir>

TabWidget::TabWidget(QWidget *parent)
    : QTabWidget(parent)
{
    setTabsClosable(true);
    setMovable(true);
    setDocumentMode(true);

    connect(this, &QTabWidget::tabCloseRequested, this, &TabWidget::onTabCloseRequested);
    connect(this, &QTabWidget::currentChanged, this, &TabWidget::onCurrentChanged);

    // Context menu
    m_contextMenu = new QMenu(this);
    m_contextMenu->addAction(QStringLiteral("新建标签页"), this, &TabWidget::onNewTabTriggered);
    m_contextMenu->addAction(QStringLiteral("关闭标签页"), this, &TabWidget::closeCurrentTab);
    m_contextMenu->addSeparator();
    m_contextMenu->addAction(QStringLiteral("关闭其他标签页"), this, [this]() {
        int current = currentIndex();
        for (int i = count() - 1; i >= 0; --i) {
            if (i != current) {
                onTabCloseRequested(i);
            }
        }
    });

    // Add initial tab
    addNewTab(QDir::homePath());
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

void TabWidget::updateTabTitle(int index, const QString &path)
{
    QDir dir(path);
    QString title = dir.dirName();
    if (title.isEmpty()) {
        title = path;
    }
    setTabText(index, title);
    setTabToolTip(index, path);
}

void TabWidget::contextMenuEvent(QContextMenuEvent *event)
{
    m_contextMenu->exec(event->globalPos());
}

void TabWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton) {
        int tabIndex = tabBar()->tabAt(event->pos());
        if (tabIndex >= 0) {
            onTabCloseRequested(tabIndex);
            return;
        }
    }
    QTabWidget::mouseReleaseEvent(event);
}
