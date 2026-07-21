#include "SplitViewContainer.h"
#include "FileBrowserWidget.h"
#include <QVBoxLayout>
#include <QApplication>
#include <QTimer>

SplitViewContainer::SplitViewContainer(const QString &path, QWidget *parent)
    : QWidget(parent)
{
    setupUi(path);
}

void SplitViewContainer::setupUi(const QString &path)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_primaryBrowser = createBrowser(path);

    m_outerSplitter = new QSplitter(Qt::Horizontal, this);
    m_outerSplitter->setChildrenCollapsible(false);
    m_outerSplitter->addWidget(m_primaryBrowser);

    layout->addWidget(m_outerSplitter);

    m_splitMode = NoSplit;
}

FileBrowserWidget* SplitViewContainer::createBrowser(const QString &path)
{
    auto *browser = new FileBrowserWidget(path, this);
    connect(browser, &FileBrowserWidget::pathChanged, this, &SplitViewContainer::pathChanged);
    connect(browser, &FileBrowserWidget::openNewTabRequested, this, &SplitViewContainer::openNewTabRequested);
    return browser;
}

void SplitViewContainer::setSplitMode(SplitMode mode)
{
    if (mode == m_splitMode) return;

    if (mode == NoSplit) {
        unsplit();
    } else if (mode == HorizontalSplit) {
        splitHorizontal();
    } else if (mode == VerticalSplit) {
        splitVertical();
    } else if (mode == QuarterSplit) {
        splitQuarter();
    }
}

void SplitViewContainer::setSplitMode(SplitMode mode, const QString &secondaryPath,
                                       const QString &thirdPath, const QString &fourthPath)
{
    if (mode == NoSplit) {
        unsplit();
        return;
    }

    if (!m_secondaryBrowser) {
        QString p = secondaryPath.isEmpty() ? m_primaryBrowser->currentPath() : secondaryPath;
        m_secondaryBrowser = createBrowser(p);
    } else if (!secondaryPath.isEmpty()) {
        m_secondaryBrowser->setPath(secondaryPath);
    }

    if (mode == QuarterSplit) {
        if (!m_thirdBrowser) {
            QString p = thirdPath.isEmpty() ? m_primaryBrowser->currentPath() : thirdPath;
            m_thirdBrowser = createBrowser(p);
        } else if (!thirdPath.isEmpty()) {
            m_thirdBrowser->setPath(thirdPath);
        }

        if (!m_fourthBrowser) {
            QString p = fourthPath.isEmpty() ? m_primaryBrowser->currentPath() : fourthPath;
            m_fourthBrowser = createBrowser(p);
        } else if (!fourthPath.isEmpty()) {
            m_fourthBrowser->setPath(fourthPath);
        }
    }

    m_splitMode = mode;
    rebuildLayout();
    emit splitModeChanged(m_splitMode);
}

void SplitViewContainer::splitHorizontal()
{
    if (m_splitMode == HorizontalSplit) return;

    if (!m_secondaryBrowser) {
        m_secondaryBrowser = createBrowser(m_primaryBrowser->currentPath());
    }

    m_splitMode = HorizontalSplit;
    rebuildLayout();
    emit splitModeChanged(m_splitMode);
}

void SplitViewContainer::splitVertical()
{
    if (m_splitMode == VerticalSplit) return;

    if (!m_secondaryBrowser) {
        m_secondaryBrowser = createBrowser(m_primaryBrowser->currentPath());
    }

    m_splitMode = VerticalSplit;
    rebuildLayout();
    emit splitModeChanged(m_splitMode);
}

void SplitViewContainer::splitQuarter()
{
    if (m_splitMode == QuarterSplit) return;

    QString curPath = m_primaryBrowser->currentPath();
    if (!m_secondaryBrowser) {
        m_secondaryBrowser = createBrowser(curPath);
    }
    if (!m_thirdBrowser) {
        m_thirdBrowser = createBrowser(curPath);
    }
    if (!m_fourthBrowser) {
        m_fourthBrowser = createBrowser(curPath);
    }

    m_splitMode = QuarterSplit;
    rebuildLayout();
    emit splitModeChanged(m_splitMode);
}

void SplitViewContainer::unsplit()
{
    if (m_splitMode == NoSplit) return;

    m_splitMode = NoSplit;
    rebuildLayout();
    emit splitModeChanged(m_splitMode);
}

void SplitViewContainer::rebuildLayout()
{
    // 从所有 splitter 中移除所有 widget（不删除）
    auto removeChildren = [](QSplitter *splitter) {
        while (splitter && splitter->count() > 0) {
            QWidget *w = splitter->widget(0);
            w->setParent(nullptr);
            w->hide();
        }
    };

    removeChildren(m_outerSplitter);
    removeChildren(m_topSplitter);
    removeChildren(m_bottomSplitter);

    // 隐藏不需要的浏览器
    auto hideBrowser = [this](FileBrowserWidget *b) {
        if (b) { b->setParent(this); b->hide(); }
    };

    // 销毁内嵌 splitter
    if (m_topSplitter) { m_topSplitter->deleteLater(); m_topSplitter = nullptr; }
    if (m_bottomSplitter) { m_bottomSplitter->deleteLater(); m_bottomSplitter = nullptr; }

    if (m_splitMode == NoSplit) {
        m_outerSplitter->setOrientation(Qt::Horizontal);
        m_outerSplitter->addWidget(m_primaryBrowser);
        m_primaryBrowser->show();
        hideBrowser(m_secondaryBrowser);
        hideBrowser(m_thirdBrowser);
        hideBrowser(m_fourthBrowser);
    } else if (m_splitMode == HorizontalSplit || m_splitMode == VerticalSplit) {
        m_outerSplitter->setOrientation(m_splitMode == HorizontalSplit ? Qt::Horizontal : Qt::Vertical);
        m_outerSplitter->addWidget(m_primaryBrowser);
        m_primaryBrowser->show();
        m_outerSplitter->addWidget(m_secondaryBrowser);
        m_secondaryBrowser->show();
        hideBrowser(m_thirdBrowser);
        hideBrowser(m_fourthBrowser);

        int total = (m_outerSplitter->orientation() == Qt::Horizontal)
                        ? m_outerSplitter->width() : m_outerSplitter->height();
        if (total <= 0) total = 1200;
        m_outerSplitter->setSizes({total / 2, total - total / 2});
    } else if (m_splitMode == QuarterSplit) {
        // 四分屏：outerSplitter(垂直) 包含 topSplitter(水平) 和 bottomSplitter(水平)
        // top:    primary | secondary
        // bottom: third   | fourth
        m_outerSplitter->setOrientation(Qt::Vertical);

        m_topSplitter = new QSplitter(Qt::Horizontal, this);
        m_topSplitter->setChildrenCollapsible(false);
        m_topSplitter->addWidget(m_primaryBrowser);
        m_primaryBrowser->show();
        m_topSplitter->addWidget(m_secondaryBrowser);
        m_secondaryBrowser->show();

        m_bottomSplitter = new QSplitter(Qt::Horizontal, this);
        m_bottomSplitter->setChildrenCollapsible(false);
        m_bottomSplitter->addWidget(m_thirdBrowser);
        m_thirdBrowser->show();
        m_bottomSplitter->addWidget(m_fourthBrowser);
        m_fourthBrowser->show();

        m_outerSplitter->addWidget(m_topSplitter);
        m_outerSplitter->addWidget(m_bottomSplitter);

        // 均分
        int totalH = m_outerSplitter->height();
        if (totalH <= 0) totalH = 800;
        m_outerSplitter->setSizes({totalH / 2, totalH - totalH / 2});

        int totalW = m_outerSplitter->width();
        if (totalW <= 0) totalW = 1200;
        m_topSplitter->setSizes({totalW / 2, totalW - totalW / 2});
        m_bottomSplitter->setSizes({totalW / 2, totalW - totalW / 2});
    }

    // 延迟刷新所有可见面板，确保布局完成后视图正确渲染
    QTimer::singleShot(0, this, [this]() {
        for (FileBrowserWidget *browser : allBrowsers()) {
            if (browser && browser->isVisible()) {
                browser->refresh();
                browser->updateGeometry();
            }
        }
        m_outerSplitter->update();
    });
}

FileBrowserWidget* SplitViewContainer::focusedBrowser() const
{
    if (m_splitMode == NoSplit) {
        return m_primaryBrowser;
    }

    QWidget *focusWidget = QApplication::focusWidget();
    if (focusWidget) {
        if (m_secondaryBrowser && m_secondaryBrowser->isAncestorOf(focusWidget)) {
            return m_secondaryBrowser;
        }
        if (m_thirdBrowser && m_thirdBrowser->isAncestorOf(focusWidget)) {
            return m_thirdBrowser;
        }
        if (m_fourthBrowser && m_fourthBrowser->isAncestorOf(focusWidget)) {
            return m_fourthBrowser;
        }
    }

    return m_primaryBrowser;
}

QList<FileBrowserWidget*> SplitViewContainer::allBrowsers() const
{
    QList<FileBrowserWidget*> list;
    list.append(m_primaryBrowser);
    if (m_secondaryBrowser && m_splitMode != NoSplit) {
        list.append(m_secondaryBrowser);
    }
    if (m_thirdBrowser && m_splitMode == QuarterSplit) {
        list.append(m_thirdBrowser);
    }
    if (m_fourthBrowser && m_splitMode == QuarterSplit) {
        list.append(m_fourthBrowser);
    }
    return list;
}

QStringList SplitViewContainer::allPaths() const
{
    QStringList paths;
    paths.append(m_primaryBrowser->currentPath());
    if (m_secondaryBrowser && m_splitMode != NoSplit) {
        paths.append(m_secondaryBrowser->currentPath());
    }
    if (m_thirdBrowser && m_splitMode == QuarterSplit) {
        paths.append(m_thirdBrowser->currentPath());
    }
    if (m_fourthBrowser && m_splitMode == QuarterSplit) {
        paths.append(m_fourthBrowser->currentPath());
    }
    return paths;
}

void SplitViewContainer::setShowHiddenFiles(bool show)
{
    m_primaryBrowser->setShowHiddenFiles(show);
    if (m_secondaryBrowser) m_secondaryBrowser->setShowHiddenFiles(show);
    if (m_thirdBrowser) m_thirdBrowser->setShowHiddenFiles(show);
    if (m_fourthBrowser) m_fourthBrowser->setShowHiddenFiles(show);
}

void SplitViewContainer::setIconSize(int size)
{
    m_primaryBrowser->setIconSize(size);
    if (m_secondaryBrowser) m_secondaryBrowser->setIconSize(size);
    if (m_thirdBrowser) m_thirdBrowser->setIconSize(size);
    if (m_fourthBrowser) m_fourthBrowser->setIconSize(size);
}
