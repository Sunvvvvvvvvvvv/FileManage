#pragma once

#include <QWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QToolBar>
#include <QAction>

class NoteEditorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NoteEditorWidget(QWidget *parent = nullptr);

    QString content() const;
    void setContent(const QString &content);

signals:
    void contentChanged();

private:
    void setupToolbar();
    void setupEditor();

    QTextEdit *m_editor = nullptr;
    QVBoxLayout *m_layout = nullptr;
    QToolBar *m_toolbar = nullptr;

    QAction *m_actBold = nullptr;
    QAction *m_actItalic = nullptr;
    QAction *m_actUnderline = nullptr;
    QAction *m_actStrikethrough = nullptr;
    QAction *m_actAlignLeft = nullptr;
    QAction *m_actAlignCenter = nullptr;
    QAction *m_actAlignRight = nullptr;
    QAction *m_actBulletList = nullptr;
    QAction *m_actNumberedList = nullptr;
    QAction *m_actUndo = nullptr;
    QAction *m_actRedo = nullptr;
};