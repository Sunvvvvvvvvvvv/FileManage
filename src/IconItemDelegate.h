#pragma once

#include <QStyledItemDelegate>
#include <QFontMetrics>

class IconItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit IconItemDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index) override;

private:
    QString elideText(const QString &text, const QFontMetrics &fm, int maxWidth) const;
};