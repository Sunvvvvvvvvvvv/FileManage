#include "FileOperationManager.h"
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QApplication>

FileOperationManager::FileOperationManager(QObject *parent)
    : QObject(parent)
{
}

void FileOperationManager::copyFiles(const QList<QFileInfo> &files)
{
    m_clipboard.paths.clear();
    for (const QFileInfo &file : files) {
        m_clipboard.paths.append(file.absoluteFilePath());
    }
    m_clipboard.op = Copy;
}

void FileOperationManager::cutFiles(const QList<QFileInfo> &files)
{
    m_clipboard.paths.clear();
    for (const QFileInfo &file : files) {
        m_clipboard.paths.append(file.absoluteFilePath());
    }
    m_clipboard.op = Cut;
}

bool FileOperationManager::pasteFiles(const QString &targetDir)
{
    if (m_clipboard.paths.isEmpty()) return false;

    bool success = false;
    if (m_clipboard.op == Copy) {
        success = performCopy(m_clipboard.paths, targetDir);
    } else {
        success = performMove(m_clipboard.paths, targetDir);
        if (success) {
            m_clipboard.paths.clear();
        }
    }
    return success;
}

bool FileOperationManager::deleteFiles(const QList<QFileInfo> &files)
{
    bool allSuccess = true;
    for (const QFileInfo &file : files) {
        if (file.isDir()) {
            if (!removeDirectory(file.absoluteFilePath())) {
                allSuccess = false;
            }
        } else {
            if (!QFile::remove(file.absoluteFilePath())) {
                allSuccess = false;
            }
        }
    }
    return allSuccess;
}

bool FileOperationManager::renameFile(const QFileInfo &file, const QString &newName)
{
    QString newPath = file.absolutePath() + QDir::separator() + newName;
    if (file.isDir()) {
        QDir dir;
        return dir.rename(file.absoluteFilePath(), newPath);
    } else {
        return QFile::rename(file.absoluteFilePath(), newPath);
    }
}

bool FileOperationManager::createFolder(const QString &parentDir, const QString &name)
{
    QDir dir(parentDir);
    return dir.mkdir(name);
}

bool FileOperationManager::hasClipboardFiles() const
{
    return !m_clipboard.paths.isEmpty();
}

FileOperationManager::Operation FileOperationManager::clipboardOperation() const
{
    return m_clipboard.op;
}

bool FileOperationManager::performCopy(const QStringList &paths, const QString &targetDir)
{
    bool allSuccess = true;
    for (const QString &path : paths) {
        QFileInfo info(path);
        QString destPath = targetDir + QDir::separator() + info.fileName();

        if (info.isDir()) {
            if (!copyDirectory(path, destPath)) {
                allSuccess = false;
            }
        } else {
            if (!QFile::copy(path, destPath)) {
                // Try to overwrite
                QFile::remove(destPath);
                if (!QFile::copy(path, destPath)) {
                    allSuccess = false;
                }
            }
        }
    }
    return allSuccess;
}

bool FileOperationManager::performMove(const QStringList &paths, const QString &targetDir)
{
    bool allSuccess = true;
    for (const QString &path : paths) {
        QFileInfo info(path);
        QString destPath = targetDir + QDir::separator() + info.fileName();

        if (info.isDir()) {
            // First try to rename (fast move on same filesystem)
            QDir dir;
            if (!dir.rename(path, destPath)) {
                // Fall back to copy + delete
                if (copyDirectory(path, destPath)) {
                    removeDirectory(path);
                } else {
                    allSuccess = false;
                }
            }
        } else {
            QFile::remove(destPath); // Overwrite if exists
            if (!QFile::rename(path, destPath)) {
                // Fall back to copy + delete
                if (QFile::copy(path, destPath)) {
                    QFile::remove(path);
                } else {
                    allSuccess = false;
                }
            }
        }
    }
    return allSuccess;
}

bool FileOperationManager::copyDirectory(const QString &srcPath, const QString &dstPath)
{
    QDir srcDir(srcPath);
    if (!srcDir.exists()) return false;

    QDir dstDir(dstPath);
    if (!dstDir.exists()) {
        if (!dstDir.mkpath(dstPath)) return false;
    }

    QFileInfoList entries = srcDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        QString srcFilePath = entry.absoluteFilePath();
        QString dstFilePath = dstPath + QDir::separator() + entry.fileName();

        if (entry.isDir()) {
            if (!copyDirectory(srcFilePath, dstFilePath)) {
                return false;
            }
        } else {
            QFile::remove(dstFilePath);
            if (!QFile::copy(srcFilePath, dstFilePath)) {
                return false;
            }
        }
    }
    return true;
}

bool FileOperationManager::removeDirectory(const QString &dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists()) return true;

    QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        if (entry.isDir()) {
            if (!removeDirectory(entry.absoluteFilePath())) {
                return false;
            }
        } else {
            if (!QFile::remove(entry.absoluteFilePath())) {
                return false;
            }
        }
    }
    return dir.rmdir(dirPath);
}
