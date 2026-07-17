#pragma once

#include <QFileSystemModel>

class FileBrowserModel : public QFileSystemModel
{
    Q_OBJECT

public:
    explicit FileBrowserModel(QObject *parent = nullptr);

    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
};