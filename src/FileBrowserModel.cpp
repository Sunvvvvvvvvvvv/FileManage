#include "FileBrowserModel.h"
#include <QFileInfo>

FileBrowserModel::FileBrowserModel(QObject *parent)
    : QFileSystemModel(parent)
{
}

QVariant FileBrowserModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
        case 0: return QStringLiteral("名称");
        case 1: return QStringLiteral("大小");
        case 2: return QStringLiteral("类型");
        case 3: return QStringLiteral("修改日期");
        default: break;
        }
    }
    return QFileSystemModel::headerData(section, orientation, role);
}

QVariant FileBrowserModel::data(const QModelIndex &index, int role) const
{
    // 处理文本对齐：后三列（大小、类型、修改日期）右对齐
    if (role == Qt::TextAlignmentRole) {
        if (index.column() == 1 || index.column() == 2 || index.column() == 3) {
            return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
        }
    }

    if (role == Qt::DisplayRole && index.column() == 2) {
        QFileInfo info = fileInfo(index);
        if (info.isDir()) {
            return QStringLiteral("文件夹");
        }
        
        QString suffix = info.suffix().toLower();
        
        static const QHash<QString, QString> typeMap = {
            { QStringLiteral("txt"), QStringLiteral("文本文档") },
            { QStringLiteral("doc"), QStringLiteral("Word 文档") },
            { QStringLiteral("docx"), QStringLiteral("Word 文档") },
            { QStringLiteral("xls"), QStringLiteral("Excel 表格") },
            { QStringLiteral("xlsx"), QStringLiteral("Excel 表格") },
            { QStringLiteral("ppt"), QStringLiteral("PowerPoint 演示") },
            { QStringLiteral("pptx"), QStringLiteral("PowerPoint 演示") },
            { QStringLiteral("pdf"), QStringLiteral("PDF 文档") },
            { QStringLiteral("jpg"), QStringLiteral("JPEG 图像") },
            { QStringLiteral("jpeg"), QStringLiteral("JPEG 图像") },
            { QStringLiteral("png"), QStringLiteral("PNG 图像") },
            { QStringLiteral("gif"), QStringLiteral("GIF 图像") },
            { QStringLiteral("bmp"), QStringLiteral("BMP 图像") },
            { QStringLiteral("ico"), QStringLiteral("图标文件") },
            { QStringLiteral("svg"), QStringLiteral("SVG 图像") },
            { QStringLiteral("mp3"), QStringLiteral("MP3 音频") },
            { QStringLiteral("wav"), QStringLiteral("WAV 音频") },
            { QStringLiteral("flac"), QStringLiteral("FLAC 音频") },
            { QStringLiteral("mp4"), QStringLiteral("MP4 视频") },
            { QStringLiteral("avi"), QStringLiteral("AVI 视频") },
            { QStringLiteral("mkv"), QStringLiteral("MKV 视频") },
            { QStringLiteral("mov"), QStringLiteral("MOV 视频") },
            { QStringLiteral("zip"), QStringLiteral("ZIP 压缩包") },
            { QStringLiteral("rar"), QStringLiteral("RAR 压缩包") },
            { QStringLiteral("7z"), QStringLiteral("7Z 压缩包") },
            { QStringLiteral("tar"), QStringLiteral("TAR 压缩包") },
            { QStringLiteral("gz"), QStringLiteral("GZ 压缩包") },
            { QStringLiteral("exe"), QStringLiteral("可执行程序") },
            { QStringLiteral("dll"), QStringLiteral("动态链接库") },
            { QStringLiteral("lib"), QStringLiteral("静态链接库") },
            { QStringLiteral("cpp"), QStringLiteral("C++ 源文件") },
            { QStringLiteral("h"), QStringLiteral("C/C++ 头文件") },
            { QStringLiteral("java"), QStringLiteral("Java 源文件") },
            { QStringLiteral("py"), QStringLiteral("Python 脚本") },
            { QStringLiteral("js"), QStringLiteral("JavaScript 文件") },
            { QStringLiteral("html"), QStringLiteral("HTML 文档") },
            { QStringLiteral("css"), QStringLiteral("CSS 样式表") },
            { QStringLiteral("json"), QStringLiteral("JSON 文件") },
            { QStringLiteral("xml"), QStringLiteral("XML 文件") },
            { QStringLiteral("md"), QStringLiteral("Markdown 文档") },
            { QStringLiteral("log"), QStringLiteral("日志文件") },
            { QStringLiteral("cfg"), QStringLiteral("配置文件") },
            { QStringLiteral("conf"), QStringLiteral("配置文件") },
            { QStringLiteral("ini"), QStringLiteral("配置文件") },
            { QStringLiteral("bat"), QStringLiteral("批处理文件") },
            { QStringLiteral("cmd"), QStringLiteral("命令脚本") },
            { QStringLiteral("sql"), QStringLiteral("SQL 脚本") },
            { QStringLiteral("db"), QStringLiteral("数据库文件") },
            { QStringLiteral("sqlite"), QStringLiteral("SQLite 数据库") },
        };
        
        if (typeMap.contains(suffix)) {
            return typeMap.value(suffix);
        }
        
        return QStringLiteral("%1 文件").arg(suffix.toUpper());
    }
    
    return QFileSystemModel::data(index, role);
}