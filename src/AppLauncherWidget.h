#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QList>
#include <QKeySequence>
#include "AppShortcut.h"

class SettingsDialog;

class AppLauncherWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AppLauncherWidget(QWidget *parent = nullptr);

    void loadShortcuts(const QList<AppShortcut> &shortcuts);
    QList<AppShortcut> shortcuts() const;

signals:
    void showHiddenFilesChanged(bool show);
    void iconSizeChanged(int size);
    void hotkeyChanged(const QKeySequence &keySequence);
    void minimizeToTrayChanged(bool minimize);
    void mouseMiddleButtonChanged(bool enable);

private:
    void setupUi();
    void rebuildLayout();

private slots:
    void onAppClicked();
    void onAddApp();
    void onWidgetContextMenu(const QPoint &pos);
    void onBtnContextMenu(const QPoint &pos);
    void onSettingsClicked();

private:
    QVBoxLayout *m_layout = nullptr;
    QPushButton *m_settingsBtn = nullptr;
    QList<QPushButton*> m_appButtons;
    QList<AppShortcut> m_shortcuts;
    SettingsDialog *m_settingsDialog = nullptr;
};
