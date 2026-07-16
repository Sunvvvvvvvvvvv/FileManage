#include "PathEdit.h"
#include <QDir>
#include <QKeyEvent>
#include <QLineEdit>

PathEdit::PathEdit(QWidget *parent)
    : QComboBox(parent)
{
    setEditable(true);
    setInsertPolicy(QComboBox::NoInsert);
    setMaxCount(20);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    setupCompleter();

    connect(this, QOverload<int>::of(&QComboBox::activated), this, &PathEdit::onActivated);
    connect(lineEdit(), &QLineEdit::editingFinished, this, &PathEdit::onEditingFinished);
}

void PathEdit::setupCompleter()
{
    m_fsModel = new QFileSystemModel(this);
    m_fsModel->setFilter(QDir::Dirs | QDir::NoDotAndDotDot);
    m_fsModel->setRootPath(QString());

    m_completer = new QCompleter(this);
    m_completer->setModel(m_fsModel);
    m_completer->setCompletionMode(QCompleter::PopupCompletion);
    m_completer->setCaseSensitivity(Qt::CaseInsensitive);

    lineEdit()->setCompleter(m_completer);
}

QString PathEdit::currentPath() const
{
    return lineEdit()->text();
}

void PathEdit::setPath(const QString &path)
{
    if (lineEdit()->text() == path) return;

    lineEdit()->setText(path);
    updateHistory(path);
}

void PathEdit::updateHistory(const QString &path)
{
    if (path.isEmpty()) return;

    int index = findText(path);
    if (index >= 0) {
        removeItem(index);
    }
    insertItem(0, path);
    setCurrentIndex(0);
}

void PathEdit::onActivated(int index)
{
    QString path = itemText(index);
    if (QDir(path).exists()) {
        emit pathActivated(path);
    }
}

void PathEdit::onEditingFinished()
{
    QString path = lineEdit()->text();
    path = QDir::fromNativeSeparators(path);

    if (QDir(path).exists()) {
        updateHistory(path);
        emit pathActivated(path);
    }
}
