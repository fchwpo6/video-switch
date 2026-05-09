#ifndef CONVERSIONTASK_H
#define CONVERSIONTASK_H

#include <QString>
#include "OutputConfig.h"

enum class TaskStatus {
    Pending,
    Running,
    Paused,
    Success,
    Failed,
    Cancelled,
    Skipped
};

struct ConversionTask {
    int id = 0;
    QString inputPath;
    QString outputPath;
    TaskStatus status = TaskStatus::Pending;
    int progress = 0;         // 0-100
    QString errorMessage;

    QString displayName() const;
    static QString statusText(TaskStatus s);
};

#endif
