#pragma once

#include <QObject>
#include <QFileInfo>
#include <QClipboard>

class FileOperationManager : public QObject
{
    Q_OBJECT

public:
    enum Operation {
        Copy,
        Cut
    };

    explicit FileOperationManager(QObject *parent = nullptr);

    void copyFiles(const QList<QFileInfo> &files);
    void cutFiles(const QList<QFileInfo> &files);
    bool pasteFiles(const QString &targetDir);
    bool deleteFiles(const QList<QFileInfo> &files);
    bool renameFile(const QFileInfo &file, const QString &newName);
    bool createFolder(const QString &parentDir, const QString &name);

    bool hasClipboardFiles() const;
    Operation clipboardOperation() const;

private:
    bool performCopy(const QStringList &paths, const QString &targetDir);
    bool performMove(const QStringList &paths, const QString &targetDir);
    bool copyDirectory(const QString &srcPath, const QString &dstPath);
    bool removeDirectory(const QString &dirPath);

    struct ClipboardData {
        QStringList paths;
        Operation op;
    };
    ClipboardData m_clipboard;
};
