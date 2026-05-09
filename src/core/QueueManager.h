#ifndef QUEUEMANAGER_H
#define QUEUEMANAGER_H

#include <QObject>
#include <QList>
#include <QReadWriteLock>
#include <memory>
#include "ConversionTask.h"
#include "OutputConfig.h"

class ConversionWorker;

enum class QueueState {
    Idle,
    Running,
    Paused
};

class QueueManager : public QObject
{
    Q_OBJECT

public:
    explicit QueueManager(QObject *parent = nullptr);
    ~QueueManager() override;

    int addTask(const QString &inputPath, const QString &outputPath,
                const OutputConfig &config);
    void removeTask(int taskId);
    void clearTasks();
    QList<ConversionTask> taskList() const;

    void start();
    void pause();
    void resume();
    void cancel();

    QueueState state() const;

signals:
    void taskProgressChanged(int taskId, int percent);
    void taskStatusChanged(int taskId, TaskStatus status, QString errorMessage);
    void stateChanged(QueueState state);
    void allFinished();

private slots:
    void onWorkerProgress(int percent);
    void onWorkerError(QString message);
    void onWorkerFinished(bool success);

private:
    void processNextTask();
    ConversionTask* findTask(int taskId);
    void setupWorker();

    mutable QReadWriteLock m_lock;
    QList<ConversionTask> m_tasks;
    int m_nextId = 1;
    int m_currentIndex = -1;
    QueueState m_state = QueueState::Idle;
    ConversionWorker *m_worker = nullptr;
    OutputConfig m_currentConfig;
};

#endif
