#include "AppLauncherWidget.h"
#include "SettingsDialog.h"
#include <QFileDialog>
#include <QMenu>
#include <QProcess>
#include <QApplication>
#include <QStyle>
#include <QFileIconProvider>
#include <QPixmap>
#include <QSvgRenderer>
#include <QDir>
#include <QPainter>
#include <QMouseEvent>

AppLauncherWidget::AppLauncherWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("appLauncher"));
    setAttribute(Qt::WA_StyledBackground);
    setupUi();
}

void AppLauncherWidget::setupUi()
{
    setFixedWidth(52);

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(4, 2, 4, 2);
    m_mainLayout->setSpacing(2);

    // 滚动区域（隐藏滚动条）
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setObjectName(QStringLiteral("launcherScrollArea"));
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_scrollContent = new QWidget();
    m_scrollContent->setObjectName(QStringLiteral("launcherScrollContent"));
    m_scrollLayout = new QVBoxLayout(m_scrollContent);
    m_scrollLayout->setContentsMargins(0, 0, 0, 0);
    m_scrollLayout->setSpacing(2);
    m_scrollLayout->setAlignment(Qt::AlignHCenter);
    m_scrollLayout->addStretch();

    m_scrollArea->setWidget(m_scrollContent);
    m_mainLayout->addWidget(m_scrollArea, 1);

    // 设置按钮（固定在底部）
    m_settingsBtn = new QPushButton(this);
    m_settingsBtn->setFixedSize(40, 40);
    m_settingsBtn->setToolTip(QStringLiteral("设置"));
    m_settingsBtn->setObjectName(QStringLiteral("settingsButton"));

    QString svgPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("resources/gear.svg"));
    if (!QFile::exists(svgPath)) {
        svgPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("gear.svg"));
    }

    QIcon settingsIcon;
    if (QFile::exists(svgPath)) {
        QPixmap pixmap(24, 24);
        pixmap.fill(Qt::transparent);
        QSvgRenderer renderer(svgPath);
        QPainter painter(&pixmap);
        renderer.render(&painter);
        settingsIcon = QIcon(pixmap);
    } else {
        settingsIcon = QApplication::style()->standardIcon(QStyle::SP_FileDialogDetailedView);
    }
    m_settingsBtn->setIcon(settingsIcon);
    m_settingsBtn->setIconSize(QSize(24, 24));

    connect(m_settingsBtn, &QPushButton::clicked, this, &AppLauncherWidget::onSettingsClicked);

    m_mainLayout->addWidget(m_settingsBtn, 0, Qt::AlignHCenter);

    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested, this, &AppLauncherWidget::onWidgetContextMenu);

    setLayout(m_mainLayout);
}

void AppLauncherWidget::rebuildLayout()
{
    // 清除现有按钮
    for (QPushButton *btn : m_appButtons) {
        m_scrollLayout->removeWidget(btn);
        btn->removeEventFilter(this);
        btn->setParent(nullptr);
        delete btn;
    }
    m_appButtons.clear();

    // 移除 stretch 以外的所有项
    while (m_scrollLayout->count() > 1) {
        QLayoutItem *item = m_scrollLayout->takeAt(0);
        delete item;
    }

    // 在 stretch 之前插入按钮
    int insertIndex = 0;
    for (const AppShortcut &shortcut : m_shortcuts) {
        QPushButton *btn = new QPushButton(m_scrollContent);
        btn->setFixedSize(40, 40);
        btn->setToolTip(shortcut.name);
        btn->setObjectName(QStringLiteral("appButton"));

        QIcon icon;
        if (!shortcut.iconPath.isEmpty() && QFile::exists(shortcut.iconPath)) {
            icon = QIcon(shortcut.iconPath);
        } else if (!shortcut.path.isEmpty()) {
            QFileInfo fileInfo(shortcut.path);
            icon = QFileIconProvider().icon(fileInfo);
        }

        if (!icon.isNull()) {
            btn->setIcon(icon);
            btn->setIconSize(QSize(28, 28));
        } else {
            icon = QApplication::style()->standardIcon(QStyle::SP_FileIcon);
            btn->setIcon(icon);
            btn->setIconSize(QSize(28, 28));
        }

        btn->setProperty("appPath", shortcut.path);
        connect(btn, &QPushButton::clicked, this, &AppLauncherWidget::onAppClicked);
        btn->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(btn, &QPushButton::customContextMenuRequested, this, &AppLauncherWidget::onBtnContextMenu);
        btn->installEventFilter(this);

        m_appButtons.append(btn);
        m_scrollLayout->insertWidget(insertIndex++, btn);
    }
}

void AppLauncherWidget::loadShortcuts(const QList<AppShortcut> &shortcuts)
{
    m_shortcuts = shortcuts;
    rebuildLayout();
}

QList<AppShortcut> AppLauncherWidget::shortcuts() const
{
    return m_shortcuts;
}

bool AppLauncherWidget::eventFilter(QObject *obj, QEvent *event)
{
    auto *btn = qobject_cast<QPushButton*>(obj);
    if (btn && m_appButtons.contains(btn)) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                m_dragIndex = m_appButtons.indexOf(btn);
                m_dragStartPos = me->globalPosition().toPoint();
                m_dragButton = btn;
                m_dragging = false;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent*>(event);
            if (m_dragButton == btn && (me->buttons() & Qt::LeftButton)) {
                int distance = (me->globalPosition().toPoint() - m_dragStartPos).manhattanLength();
                if (!m_dragging && distance > QApplication::startDragDistance()) {
                    m_dragging = true;
                }
                if (m_dragging) {
                    // 查找鼠标下方的目标按钮
                    QPoint localPos = m_scrollContent->mapFromGlobal(me->globalPosition().toPoint());
                    for (int i = 0; i < m_appButtons.size(); ++i) {
                        if (i == m_dragIndex) continue;
                        QPushButton *targetBtn = m_appButtons[i];
                        QRect btnRect = targetBtn->geometry();
                        if (btnRect.contains(localPos)) {
                            // 交换位置
                            if (i != m_dragIndex) {
                                m_shortcuts.move(m_dragIndex, i);
                                m_appButtons.move(m_dragIndex, i);
                                m_dragIndex = i;
                                rebuildLayoutDrag();
                            }
                            break;
                        }
                    }
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                if (m_dragging) {
                    m_dragging = false;
                    m_dragButton = nullptr;
                    m_dragIndex = -1;
                    return true; // 吞掉释放事件，不触发 click
                }
                m_dragButton = nullptr;
                m_dragIndex = -1;
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

void AppLauncherWidget::rebuildLayoutDrag()
{
    // 只重新排列 widget 在 layout 中的顺序，不重建按钮
    while (m_scrollLayout->count() > 0) {
        QLayoutItem *item = m_scrollLayout->takeAt(0);
        // 不删除 item，只取出
        delete item;
    }

    for (int i = 0; i < m_appButtons.size(); ++i) {
        m_scrollLayout->addWidget(m_appButtons[i]);
    }
    m_scrollLayout->addStretch();
}

void AppLauncherWidget::onAppClicked()
{
    if (m_dragging) return; // 拖拽过程中不触发点击

    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;

    QString path = btn->property("appPath").toString();
    if (!path.isEmpty()) {
        QProcess::startDetached(path);
    }
}

void AppLauncherWidget::onAddApp()
{
    QString filePath = QFileDialog::getOpenFileName(this,
        QStringLiteral("选择程序"),
        QString(),
        QStringLiteral("可执行文件 (*.exe);;所有文件 (*.*)"));

    if (!filePath.isEmpty()) {
        QFileInfo fileInfo(filePath);
        QString name = fileInfo.baseName();

        AppShortcut shortcut;
        shortcut.name = name;
        shortcut.path = filePath;
        shortcut.iconPath = QString();

        m_shortcuts.append(shortcut);
        rebuildLayout();
    }
}

void AppLauncherWidget::onWidgetContextMenu(const QPoint &pos)
{
    QMenu menu(this);
    menu.addAction(QStringLiteral("添加程序"), this, &AppLauncherWidget::onAddApp);
    menu.exec(mapToGlobal(pos));
}

void AppLauncherWidget::onBtnContextMenu(const QPoint &pos)
{
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;

    QMenu menu(this);
    menu.addAction(QStringLiteral("删除"), this, [this, btn]() {
        int index = m_appButtons.indexOf(btn);
        if (index >= 0) {
            m_shortcuts.removeAt(index);
            m_appButtons.removeAt(index);
            m_scrollLayout->removeWidget(btn);
            btn->removeEventFilter(this);
            btn->setParent(nullptr);
            delete btn;
        }
    });

    menu.exec(btn->mapToGlobal(pos));
}

void AppLauncherWidget::onSettingsClicked()
{
    if (!m_settingsDialog) {
        m_settingsDialog = new SettingsDialog(this);
        connect(m_settingsDialog, &SettingsDialog::showHiddenFilesChanged, this, &AppLauncherWidget::showHiddenFilesChanged);
        connect(m_settingsDialog, &SettingsDialog::iconSizeChanged, this, &AppLauncherWidget::iconSizeChanged);
        connect(m_settingsDialog, &SettingsDialog::hotkeyChanged, this, &AppLauncherWidget::hotkeyChanged);
        connect(m_settingsDialog, &SettingsDialog::minimizeToTrayChanged, this, &AppLauncherWidget::minimizeToTrayChanged);
        connect(m_settingsDialog, &SettingsDialog::mouseMiddleButtonChanged, this, &AppLauncherWidget::mouseMiddleButtonChanged);
        connect(m_settingsDialog, &SettingsDialog::themeChanged, this, &AppLauncherWidget::themeChanged);
    }
    m_settingsDialog->exec();
}
