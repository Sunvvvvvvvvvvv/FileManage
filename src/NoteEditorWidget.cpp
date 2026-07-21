#include "NoteEditorWidget.h"
#include <QIcon>
#include <QTextCharFormat>
#include <QTextBlockFormat>
#include <QTextList>
#include <QFont>

NoteEditorWidget::NoteEditorWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("noteEditor"));
    setAttribute(Qt::WA_StyledBackground);
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    setupToolbar();
    setupEditor();
}

void NoteEditorWidget::setupToolbar()
{
    m_toolbar = new QToolBar(this);
    m_toolbar->setObjectName(QStringLiteral("noteToolbar"));
    m_toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_toolbar->setMovable(false);

    m_actUndo = new QAction(QIcon::fromTheme("edit-undo"), QStringLiteral("撤销"), this);
    m_actRedo = new QAction(QIcon::fromTheme("edit-redo"), QStringLiteral("重做"), this);

    m_actBold = new QAction(QIcon::fromTheme("format-text-bold"), QStringLiteral("加粗"), this);
    m_actBold->setCheckable(true);
    m_actItalic = new QAction(QIcon::fromTheme("format-text-italic"), QStringLiteral("斜体"), this);
    m_actItalic->setCheckable(true);
    m_actUnderline = new QAction(QIcon::fromTheme("format-text-underline"), QStringLiteral("下划线"), this);
    m_actUnderline->setCheckable(true);
    m_actStrikethrough = new QAction(QIcon::fromTheme("format-text-strikethrough"), QStringLiteral("删除线"), this);
    m_actStrikethrough->setCheckable(true);

    m_actAlignLeft = new QAction(QIcon::fromTheme("format-justify-left"), QStringLiteral("左对齐"), this);
    m_actAlignLeft->setCheckable(true);
    m_actAlignCenter = new QAction(QIcon::fromTheme("format-justify-center"), QStringLiteral("居中"), this);
    m_actAlignCenter->setCheckable(true);
    m_actAlignRight = new QAction(QIcon::fromTheme("format-justify-right"), QStringLiteral("右对齐"), this);
    m_actAlignRight->setCheckable(true);

    m_actBulletList = new QAction(QIcon::fromTheme("format-list-bulleted"), QStringLiteral("项目符号"), this);
    m_actBulletList->setCheckable(true);
    m_actNumberedList = new QAction(QIcon::fromTheme("format-list-numbered"), QStringLiteral("编号列表"), this);
    m_actNumberedList->setCheckable(true);

    m_toolbar->addAction(m_actUndo);
    m_toolbar->addAction(m_actRedo);
    m_toolbar->addSeparator();
    m_toolbar->addAction(m_actBold);
    m_toolbar->addAction(m_actItalic);
    m_toolbar->addAction(m_actUnderline);
    m_toolbar->addAction(m_actStrikethrough);
    m_toolbar->addSeparator();
    m_toolbar->addAction(m_actAlignLeft);
    m_toolbar->addAction(m_actAlignCenter);
    m_toolbar->addAction(m_actAlignRight);
    m_toolbar->addSeparator();
    m_toolbar->addAction(m_actBulletList);
    m_toolbar->addAction(m_actNumberedList);

    m_layout->addWidget(m_toolbar);
}

void NoteEditorWidget::setupEditor()
{
    m_editor = new QTextEdit(this);
    m_editor->setObjectName(QStringLiteral("noteEditorView"));
    m_editor->setAcceptRichText(true);
    m_editor->setTabChangesFocus(false);
    m_editor->setFont(QFont(QStringLiteral("Microsoft YaHei"), 12));

    connect(m_actUndo, &QAction::triggered, m_editor, &QTextEdit::undo);
    connect(m_actRedo, &QAction::triggered, m_editor, &QTextEdit::redo);

    connect(m_actBold, &QAction::triggered, this, [this](bool checked) {
        m_editor->setFontWeight(checked ? QFont::Bold : QFont::Normal);
    });
    connect(m_actItalic, &QAction::triggered, this, [this](bool checked) {
        m_editor->setFontItalic(checked);
    });
    connect(m_actUnderline, &QAction::triggered, this, [this](bool checked) {
        m_editor->setFontUnderline(checked);
    });
    connect(m_actStrikethrough, &QAction::triggered, this, [this](bool checked) {
        QTextCharFormat format;
        format.setFontStrikeOut(checked);
        m_editor->mergeCurrentCharFormat(format);
    });

    connect(m_actAlignLeft, &QAction::triggered, this, [this]() {
        m_editor->setAlignment(Qt::AlignLeft);
    });
    connect(m_actAlignCenter, &QAction::triggered, this, [this]() {
        m_editor->setAlignment(Qt::AlignCenter);
    });
    connect(m_actAlignRight, &QAction::triggered, this, [this]() {
        m_editor->setAlignment(Qt::AlignRight);
    });

    connect(m_actBulletList, &QAction::triggered, this, [this](bool checked) {
        QTextCursor cursor = m_editor->textCursor();
        if (checked) {
            QTextListFormat listFormat;
            listFormat.setStyle(QTextListFormat::ListDisc);
            listFormat.setIndent(1);
            cursor.createList(listFormat);
        } else {
            QTextBlockFormat fmt;
            fmt.setObjectIndex(-1);
            cursor.setBlockFormat(fmt);
        }
        m_editor->setTextCursor(cursor);
        m_actNumberedList->setChecked(false);
    });

    connect(m_actNumberedList, &QAction::triggered, this, [this](bool checked) {
        QTextCursor cursor = m_editor->textCursor();
        if (checked) {
            QTextListFormat listFormat;
            listFormat.setStyle(QTextListFormat::ListDecimal);
            listFormat.setIndent(1);
            cursor.createList(listFormat);
        } else {
            QTextBlockFormat fmt;
            fmt.setObjectIndex(-1);
            cursor.setBlockFormat(fmt);
        }
        m_editor->setTextCursor(cursor);
        m_actBulletList->setChecked(false);
    });

    connect(m_editor, &QTextEdit::textChanged, this, &NoteEditorWidget::contentChanged);

    m_layout->addWidget(m_editor);
}

QString NoteEditorWidget::content() const
{
    return m_editor->toHtml();
}

void NoteEditorWidget::setContent(const QString &content)
{
    m_editor->setHtml(content);
}