#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QList>
#include <QKeySequence>
#include <QPoint>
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
    void themeChanged(int theme);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void setupUi();
    void rebuildLayout();
    void rebuildLayoutDrag();

private slots:
    void onAppClicked();
    void onAddApp();
    void onWidgetContextMenu(const QPoint &pos);
    void onBtnContextMenu(const QPoint &pos);
    void onSettingsClicked();

private:
    QVBoxLayout *m_mainLayout = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_scrollContent = nullptr;
    QVBoxLayout *m_scrollLayout = nullptr;
    QPushButton *m_settingsBtn = nullptr;
    QList<QPushButton*> m_appButtons;
    QList<AppShortcut> m_shortcuts;
    SettingsDialog *m_settingsDialog = nullptr;

    // 拖拽状态
    bool m_dragging = false;
    int m_dragIndex = -1;
    QPoint m_dragStartPos;
    QPushButton *m_dragButton = nullptr;
};
