#pragma once

#include <QWidget>
#include <QSplitter>

class FileBrowserWidget;

class SplitViewContainer : public QWidget
{
    Q_OBJECT

public:
    enum SplitMode {
        NoSplit = 0,
        HorizontalSplit,  // 左右分屏
        VerticalSplit,    // 上下分屏
        QuarterSplit      // 四分屏 (2x2)
    };

    explicit SplitViewContainer(const QString &path, QWidget *parent = nullptr);

    SplitMode splitMode() const { return m_splitMode; }
    void setSplitMode(SplitMode mode);
    void setSplitMode(SplitMode mode, const QString &secondaryPath,
                      const QString &thirdPath = QString(), const QString &fourthPath = QString());

    void splitHorizontal();
    void splitVertical();
    void splitQuarter();
    void unsplit();

    FileBrowserWidget* primaryBrowser() const { return m_primaryBrowser; }
    FileBrowserWidget* secondaryBrowser() const { return m_secondaryBrowser; }
    FileBrowserWidget* thirdBrowser() const { return m_thirdBrowser; }
    FileBrowserWidget* fourthBrowser() const { return m_fourthBrowser; }
    FileBrowserWidget* focusedBrowser() const;

    QList<FileBrowserWidget*> allBrowsers() const;

    QStringList allPaths() const;

    void setShowHiddenFiles(bool show);
    void setIconSize(int size);

signals:
    void pathChanged(const QString &path);
    void openNewTabRequested(const QString &path);
    void splitModeChanged(SplitMode mode);

private:
    void setupUi(const QString &path);
    void rebuildLayout();
    FileBrowserWidget* createBrowser(const QString &path);

    SplitMode m_splitMode = NoSplit;
    QSplitter *m_outerSplitter = nullptr;
    QSplitter *m_topSplitter = nullptr;
    QSplitter *m_bottomSplitter = nullptr;
    FileBrowserWidget *m_primaryBrowser = nullptr;
    FileBrowserWidget *m_secondaryBrowser = nullptr;
    FileBrowserWidget *m_thirdBrowser = nullptr;
    FileBrowserWidget *m_fourthBrowser = nullptr;
};
