#ifndef PROGRESSPANEL_H
#define PROGRESSPANEL_H

#include <QWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QLabel>
#include "core/QueueManager.h"

class ProgressPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ProgressPanel(QWidget *parent = nullptr);

    void setQueueManager(QueueManager *qm);
    void setCurrentTask(const QString &taskName);
    void setQueueInfo(int total, int current);

public slots:
    void onTaskProgress(int taskId, int percent);
    void onTaskStatusChanged(int taskId, TaskStatus status, const QString &error);
    void onStateChanged(QueueState state);

signals:
    void startRequested();
    void pauseRequested();
    void resumeRequested();
    void cancelRequested();

private:
    QProgressBar *m_progressBar;
    QLabel *m_taskLabel;
    QLabel *m_queueInfoLabel;
    QLabel *m_statusLabel;
    QPushButton *m_startBtn;
    QPushButton *m_pauseBtn;
    QPushButton *m_cancelBtn;

    int m_totalTasks = 0;
    int m_currentTask = 0;

    void setupUI();
    void updateButtonStates(QueueState state);
};

#endif
