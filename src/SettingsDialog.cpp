#include "SettingsDialog.h"
#include "SettingsManager.h"
#include <QApplication>
#include <QStyle>
#include <QFile>
#include <QTextStream>
#include <QCoreApplication>
#include <QDir>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
}

void SettingsDialog::setupUi()
{
    setWindowTitle(QStringLiteral("设置"));
    resize(400, 400);
    setModal(true);

    m_tabWidget = new QTabWidget(this);
    setupSettingsPage();
    setupHelpPage();

    QPushButton *okBtn = new QPushButton(QStringLiteral("确定"), this);
    QPushButton *cancelBtn = new QPushButton(QStringLiteral("取消"), this);

    connect(okBtn, &QPushButton::clicked, this, &SettingsDialog::onOkClicked);
    connect(cancelBtn, &QPushButton::clicked, this, &SettingsDialog::onCancelClicked);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_tabWidget);
    mainLayout->addLayout(btnLayout);

    setLayout(mainLayout);
}

void SettingsDialog::setupSettingsPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);

    // 主题设置
    QLabel *themeLabel = new QLabel(QStringLiteral("主题"), page);
    layout->addWidget(themeLabel);

    m_themeGroup = new QButtonGroup(this);
    m_themeGroup->setExclusive(true);

    m_radioDarkTheme = new QRadioButton(QStringLiteral("暗色主题"), page);
    m_themeGroup->addButton(m_radioDarkTheme, 0);

    m_radioLightTheme = new QRadioButton(QStringLiteral("亮色主题"), page);
    m_themeGroup->addButton(m_radioLightTheme, 1);

    m_originalTheme = SettingsManager::instance().loadTheme();
    if (m_originalTheme == 1) {
        m_radioLightTheme->setChecked(true);
    } else {
        m_radioDarkTheme->setChecked(true);
    }

    layout->addWidget(m_radioDarkTheme);
    layout->addWidget(m_radioLightTheme);

    layout->addSpacing(16);

    m_chkShowHiddenFiles = new QCheckBox(QStringLiteral("显示隐藏文件"), page);
    m_originalShowHidden = SettingsManager::instance().loadShowHiddenFiles();
    m_chkShowHiddenFiles->setChecked(m_originalShowHidden);
    connect(m_chkShowHiddenFiles, &QCheckBox::toggled, this, &SettingsDialog::onShowHiddenFilesChanged);
    layout->addWidget(m_chkShowHiddenFiles);

    layout->addSpacing(16);

    m_chkMinimizeToTray = new QCheckBox(QStringLiteral("关闭时最小化到系统托盘"), page);
    m_originalMinimizeToTray = SettingsManager::instance().loadMinimizeToTray();
    m_chkMinimizeToTray->setChecked(m_originalMinimizeToTray);
    layout->addWidget(m_chkMinimizeToTray);

    layout->addSpacing(16);

    QLabel *iconSizeLabel = new QLabel(QStringLiteral("图标大小"), page);
    layout->addWidget(iconSizeLabel);

    m_iconSizeGroup = new QButtonGroup(this);
    m_iconSizeGroup->setExclusive(true);

    m_radioSmall = new QRadioButton(QStringLiteral("小"), page);
    m_radioSmall->setChecked(false);
    m_iconSizeGroup->addButton(m_radioSmall, 16);

    m_radioMedium = new QRadioButton(QStringLiteral("中"), page);
    m_radioMedium->setChecked(false);
    m_iconSizeGroup->addButton(m_radioMedium, 32);

    m_radioLarge = new QRadioButton(QStringLiteral("大"), page);
    m_radioLarge->setChecked(false);
    m_iconSizeGroup->addButton(m_radioLarge, 48);

    m_originalIconSize = SettingsManager::instance().loadIconSize();
    switch (m_originalIconSize) {
    case 16: m_radioSmall->setChecked(true); break;
    case 48: m_radioLarge->setChecked(true); break;
    default: m_radioMedium->setChecked(true); break;
    }

    connect(m_iconSizeGroup, &QButtonGroup::idClicked, this, &SettingsDialog::onIconSizeChanged);

    layout->addWidget(m_radioSmall);
    layout->addWidget(m_radioMedium);
    layout->addWidget(m_radioLarge);

    layout->addSpacing(16);

    QLabel *hotkeyLabel = new QLabel(QStringLiteral("全局快捷键（显示/隐藏窗口）"), page);
    layout->addWidget(hotkeyLabel);

    m_hotkeyEdit = new QKeySequenceEdit(page);
    QString savedHotkey = SettingsManager::instance().loadHotkey();
    m_originalHotkey = QKeySequence::fromString(savedHotkey);
    m_hotkeyEdit->setKeySequence(m_originalHotkey);
    layout->addWidget(m_hotkeyEdit);

    layout->addSpacing(8);

    m_chkMouseMiddleButton = new QCheckBox(QStringLiteral("鼠标中键显示/隐藏窗口"), page);
    m_originalMouseMiddleButton = SettingsManager::instance().loadMouseMiddleButton();
    m_chkMouseMiddleButton->setChecked(m_originalMouseMiddleButton);
    layout->addWidget(m_chkMouseMiddleButton);

    layout->addStretch();

    m_tabWidget->addTab(page, QStringLiteral("设置"));
}

void SettingsDialog::setupHelpPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);

    QTextEdit *helpText = new QTextEdit(page);
    helpText->setReadOnly(true);

    QString helpPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("resources/help.html"));
    if (!QFile::exists(helpPath)) {
        helpPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("help.html"));
    }

    QString helpContent;
    if (QFile::exists(helpPath)) {
        QFile file(helpPath);
        if (file.open(QFile::ReadOnly | QFile::Text)) {
            QTextStream stream(&file);
            helpContent = stream.readAll();
            file.close();
        }
    }

    if (helpContent.isEmpty()) {
        helpContent = QStringLiteral("<h2>FileManage 使用帮助</h2><p>帮助文件加载失败。</p>");
    }

    helpText->setHtml(helpContent);

    layout->addWidget(helpText);

    m_tabWidget->addTab(page, QStringLiteral("帮助"));
}

void SettingsDialog::onShowHiddenFilesChanged(bool checked)
{
    emit showHiddenFilesChanged(checked);
}

void SettingsDialog::onIconSizeChanged(int id)
{
    emit iconSizeChanged(id);
}

void SettingsDialog::onOkClicked()
{
    m_originalShowHidden = m_chkShowHiddenFiles->isChecked();
    emit minimizeToTrayChanged(m_chkMinimizeToTray->isChecked());
    m_originalMinimizeToTray = m_chkMinimizeToTray->isChecked();

    QKeySequence seq = m_hotkeyEdit->keySequence();
    if (seq != m_originalHotkey) {
        SettingsManager::instance().saveHotkey(seq.toString());
        emit hotkeyChanged(seq);
        m_originalHotkey = seq;
    }

    bool mouseMiddle = m_chkMouseMiddleButton->isChecked();
    if (mouseMiddle != m_originalMouseMiddleButton) {
        SettingsManager::instance().saveMouseMiddleButton(mouseMiddle);
        emit mouseMiddleButtonChanged(mouseMiddle);
        m_originalMouseMiddleButton = mouseMiddle;
    }

    int theme = m_themeGroup->checkedId();
    if (theme != m_originalTheme) {
        SettingsManager::instance().saveTheme(theme);
        emit themeChanged(theme);
        m_originalTheme = theme;
    }

    int iconSize = m_iconSizeGroup->checkedId();
    m_originalIconSize = iconSize;

    accept();
}

void SettingsDialog::onCancelClicked()
{
    onShowHiddenFilesChanged(m_originalShowHidden);
    emit iconSizeChanged(m_originalIconSize);
    emit minimizeToTrayChanged(m_originalMinimizeToTray);
    emit hotkeyChanged(m_originalHotkey);
    emit mouseMiddleButtonChanged(m_originalMouseMiddleButton);

    // 恢复主题
    if (m_themeGroup->checkedId() != m_originalTheme) {
        emit themeChanged(m_originalTheme);
    }

    reject();
}
