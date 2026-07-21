#include "IconItemDelegate.h"
#include <QPainter>
#include <QApplication>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QHelpEvent>
#include <QToolTip>
#include <QAbstractItemView>

IconItemDelegate::IconItemDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void IconItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    QStyledItemDelegate::initStyleOption(&opt, index);

    painter->save();

    // 绘制背景
    if (opt.state & QStyle::State_Selected) {
        painter->fillRect(opt.rect, opt.palette.brush(QPalette::Highlight));
    } else if (opt.state & QStyle::State_MouseOver) {
        QColor hoverColor = opt.palette.color(QPalette::Highlight);
        hoverColor.setAlpha(40);
        painter->fillRect(opt.rect, hoverColor);
    }

    // 绘制图标
    QRect iconRect = opt.rect;
    iconRect.setHeight(opt.decorationSize.height() + 4);
    iconRect.moveTop(opt.rect.top() + 4);

    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled)) {
        mode = QIcon::Disabled;
    } else if (opt.state & QStyle::State_Selected) {
        mode = QIcon::Selected;
    }
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;
    opt.icon.paint(painter, iconRect, opt.decorationAlignment, mode, state);

    // 绘制文本（最多2行）
    QRect textRect = opt.rect;
    textRect.setTop(iconRect.bottom() + 6);
    textRect.setHeight(opt.rect.bottom() - textRect.top());
    textRect.adjust(2, 0, -2, 0);

    QString text = opt.text;
    QFontMetrics fm(opt.font);
    int maxWidth = textRect.width();

    // 计算可以显示多少行
    int lineHeight = fm.height();
    int maxLines = 2;
    int maxTextHeight = lineHeight * maxLines;

    // 换行处理
    QStringList lines;
    QString remaining = text;
    while (!remaining.isEmpty() && lines.size() < maxLines) {
        int breakPos = 0;
        // 查找合适的断点
        for (int i = 0; i < remaining.length(); ++i) {
            if (fm.horizontalAdvance(remaining.left(i + 1)) > maxWidth) {
                break;
            }
            breakPos = i + 1;
        }

        if (breakPos == 0) {
            // 连一个字符都放不下的情况
            breakPos = 1;
        }

        lines.append(remaining.left(breakPos));
        remaining = remaining.mid(breakPos);
    }

    // 如果还有剩余文本，最后一行添加省略号
    if (!remaining.isEmpty() && !lines.isEmpty()) {
        QString lastLine = lines.last();
        QString elided = elideText(lastLine + remaining, fm, maxWidth);
        lines[lines.size() - 1] = elided;
    }

    // 绘制文本行
    painter->setPen(opt.state & QStyle::State_Selected ? opt.palette.color(QPalette::HighlightedText) : opt.palette.color(QPalette::Text));
    painter->setFont(opt.font);

    int y = textRect.top();
    for (const QString &line : lines) {
        QRect lineRect(textRect.left(), y, textRect.width(), lineHeight);
        painter->drawText(lineRect, Qt::AlignHCenter | Qt::AlignTop, line);
        y += lineHeight;
    }

    painter->restore();
}

QSize IconItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);
    QFontMetrics fm(option.font);
    int textHeight = fm.height() * 2 + 8;
    size.setHeight(size.height() + textHeight);
    return size;
}

bool IconItemDelegate::helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    if (!event || !view || !index.isValid()) {
        return QStyledItemDelegate::helpEvent(event, view, option, index);
    }

    if (event->type() == QEvent::ToolTip) {
        QString text = index.data(Qt::DisplayRole).toString();
        QFontMetrics fm(option.font);
        int iconHeight = option.decorationSize.height() + 4;
        int textAreaWidth = option.rect.width() - 4;
        int lineHeight = fm.height();
        int maxLines = 2;
        int maxTextWidth = textAreaWidth;

        // 检查文本是否被截断（超过2行）
        QString remaining = text;
        int lineCount = 0;
        while (!remaining.isEmpty() && lineCount < maxLines) {
            int breakPos = 0;
            for (int i = 0; i < remaining.length(); ++i) {
                if (fm.horizontalAdvance(remaining.left(i + 1)) > maxTextWidth) {
                    break;
                }
                breakPos = i + 1;
            }
            if (breakPos == 0) breakPos = 1;
            remaining = remaining.mid(breakPos);
            lineCount++;
        }

        // 如果文本被截断，显示Tooltip
        if (!remaining.isEmpty()) {
            QToolTip::showText(event->globalPos(), text, view);
            return true;
        }
    }

    return QStyledItemDelegate::helpEvent(event, view, option, index);
}

QString IconItemDelegate::elideText(const QString &text, const QFontMetrics &fm, int maxWidth) const
{
    if (fm.horizontalAdvance(text) <= maxWidth) {
        return text;
    }

    QString elided = text;
    while (!elided.isEmpty() && fm.horizontalAdvance(elided + QStringLiteral("...")) > maxWidth) {
        elided.chop(1);
    }
    return elided + QStringLiteral("...");
}