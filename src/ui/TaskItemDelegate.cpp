#include "TaskItemDelegate.h"
#include "core/ConversionTask.h"
#include <QPainter>
#include <QApplication>

void TaskItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    // Background
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(option.rect, QColor("#3a3f4b"));
    } else if (index.row() % 2 == 0) {
        painter->fillRect(option.rect, QColor("#282c34"));
    } else {
        painter->fillRect(option.rect, QColor("#21252b"));
    }

    int id = index.data(Qt::UserRole).toInt();
    QString name = index.data(Qt::DisplayRole).toString();
    TaskStatus status = static_cast<TaskStatus>(index.data(Qt::UserRole + 1).toInt());
    int progress = index.data(Qt::UserRole + 2).toInt();

    QRect r = option.rect.adjusted(8, 4, -8, -4);

    // Status icon
    QColor iconColor;
    QString icon;
    switch (status) {
        case TaskStatus::Success:   iconColor = QColor("#98c379"); icon = "OK"; break;
        case TaskStatus::Failed:    iconColor = QColor("#e06c75"); icon = "X"; break;
        case TaskStatus::Running:   iconColor = QColor("#61afef"); icon = ">"; break;
        case TaskStatus::Paused:    iconColor = QColor("#e5c07b"); icon = "||"; break;
        case TaskStatus::Cancelled: iconColor = QColor("#e06c75"); icon = "X"; break;
        case TaskStatus::Skipped:   iconColor = QColor("#5c6370"); icon = "-"; break;
        default:                    iconColor = QColor("#abb2bf"); icon = "o"; break;
    }

    QFont iconFont = painter->font();
    iconFont.setPointSize(12);
    painter->setFont(iconFont);
    painter->setPen(iconColor);
    painter->drawText(r.x(), r.y() + 18, icon);

    // File name
    QFont nameFont = painter->font();
    nameFont.setPointSize(10);
    painter->setFont(nameFont);
    painter->setPen(QColor("#abb2bf"));
    r.setX(r.x() + 22);
    painter->drawText(r.x(), r.y() + 14, name);

    // Progress bar (only for Running)
    if (status == TaskStatus::Running) {
        int barY = r.y() + 22;
        int barH = 4;
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#3e4451"));
        painter->drawRoundedRect(r.x(), barY, r.width(), barH, 2, 2);
        painter->setBrush(QColor("#61afef"));
        int fillW = qMax(4, r.width() * progress / 100);
        painter->drawRoundedRect(r.x(), barY, fillW, barH, 2, 2);

        painter->setPen(QColor("#5c6370"));
        QFont pFont = painter->font();
        pFont.setPointSize(8);
        painter->setFont(pFont);
        painter->drawText(r.x(), barY + 16, QString("%1%").arg(progress));
    }

    // Status text
    QFont sFont = painter->font();
    sFont.setPointSize(8);
    painter->setFont(sFont);
    painter->setPen(iconColor);
    QString stext = ConversionTask::statusText(status);
    if (status == TaskStatus::Running) {
        painter->drawText(r.x() + r.width() - 60, r.y() + 14, stext);
    } else {
        painter->drawText(r.x(), r.y() + 38, stext);
    }

    painter->restore();
}

QSize TaskItemDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return QSize(200, 52);
}
