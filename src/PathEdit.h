#pragma once

#include <QComboBox>
#include <QFileSystemModel>
#include <QCompleter>

class PathEdit : public QComboBox
{
    Q_OBJECT

public:
    explicit PathEdit(QWidget *parent = nullptr);

    QString currentPath() const;
    void setPath(const QString &path);

signals:
    void pathActivated(const QString &path);

private slots:
    void onActivated(int index);
    void onEditingFinished();

private:
    void updateHistory(const QString &path);
    void setupCompleter();

    QStringList m_history;
    QFileSystemModel *m_fsModel = nullptr;
    QCompleter *m_completer = nullptr;
};
