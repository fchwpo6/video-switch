#include "ConversionTask.h"
#include <QFileInfo>

QString ConversionTask::displayName() const
{
    return QFileInfo(inputPath).fileName();
}

QString ConversionTask::statusText(TaskStatus s)
{
    switch (s) {
        case TaskStatus::Pending:   return "待转换";
        case TaskStatus::Running:   return "转换中...";
        case TaskStatus::Paused:    return "已暂停";
        case TaskStatus::Success:   return "完成";
        case TaskStatus::Failed:    return "失败";
        case TaskStatus::Cancelled: return "已取消";
        case TaskStatus::Skipped:   return "已跳过";
    }
    return "";
}
