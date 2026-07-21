#pragma once

#include <QDialog>
#include <QTabWidget>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QRadioButton>
#include <QButtonGroup>
#include <QKeySequenceEdit>

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);

signals:
    void showHiddenFilesChanged(bool show);
    void iconSizeChanged(int size);
    void hotkeyChanged(const QKeySequence &keySequence);
    void minimizeToTrayChanged(bool minimize);
    void mouseMiddleButtonChanged(bool enable);
    void themeChanged(int theme);

private slots:
    void onShowHiddenFilesChanged(bool checked);
    void onIconSizeChanged(int id);
    void onOkClicked();
    void onCancelClicked();

private:
    void setupUi();
    void setupSettingsPage();
    void setupHelpPage();

    QTabWidget *m_tabWidget = nullptr;

    QCheckBox *m_chkShowHiddenFiles = nullptr;
    QButtonGroup *m_iconSizeGroup = nullptr;
    QRadioButton *m_radioSmall = nullptr;
    QRadioButton *m_radioMedium = nullptr;
    QRadioButton *m_radioLarge = nullptr;

    QCheckBox *m_chkMinimizeToTray = nullptr;
    QKeySequenceEdit *m_hotkeyEdit = nullptr;
    QCheckBox *m_chkMouseMiddleButton = nullptr;

    QButtonGroup *m_themeGroup = nullptr;
    QRadioButton *m_radioDarkTheme = nullptr;
    QRadioButton *m_radioLightTheme = nullptr;

    bool m_originalShowHidden = false;
    int m_originalIconSize = 0;
    QKeySequence m_originalHotkey;
    bool m_originalMinimizeToTray = true;
    bool m_originalMouseMiddleButton = false;
    int m_originalTheme = 0;
};
