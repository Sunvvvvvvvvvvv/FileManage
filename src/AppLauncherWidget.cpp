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

AppLauncherWidget::AppLauncherWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void AppLauncherWidget::setupUi()
{
    setFixedWidth(60);

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(2, 2, 2, 2);
    m_layout->setSpacing(2);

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

    m_layout->addStretch();
    m_layout->addWidget(m_settingsBtn);

    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested, this, &AppLauncherWidget::onWidgetContextMenu);

    setLayout(m_layout);
}

void AppLauncherWidget::rebuildLayout()
{
    for (QPushButton *btn : m_appButtons) {
        m_layout->removeWidget(btn);
        btn->setParent(nullptr);
        delete btn;
    }
    m_appButtons.clear();

    while (m_layout->count() > 2) {
        QLayoutItem *item = m_layout->takeAt(1);
        delete item;
    }

    for (const AppShortcut &shortcut : m_shortcuts) {
        QPushButton *btn = new QPushButton(this);
        btn->setFixedSize(48, 48);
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
            btn->setIconSize(QSize(32, 32));
        } else {
            icon = QApplication::style()->standardIcon(QStyle::SP_FileIcon);
            btn->setIcon(icon);
            btn->setIconSize(QSize(32, 32));
        }

        btn->setProperty("appPath", shortcut.path);
        connect(btn, &QPushButton::clicked, this, &AppLauncherWidget::onAppClicked);
        btn->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(btn, &QPushButton::customContextMenuRequested, this, &AppLauncherWidget::onBtnContextMenu);

        m_appButtons.append(btn);
        m_layout->insertWidget(0, btn);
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

void AppLauncherWidget::onAppClicked()
{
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
            m_layout->removeWidget(btn);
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
    }
    m_settingsDialog->exec();
}