#include "QueueManager.h"
#include "ConversionWorker.h"

QueueManager::QueueManager(QObject *parent)
    : QObject(parent)
{
    // Worker will be created in processNextTask()
}

QueueManager::~QueueManager()
{
    cancel();
    delete m_worker;
}

void QueueManager::setupWorker()
{
    m_worker = new ConversionWorker(this);
    connect(m_worker, &ConversionWorker::progressChanged,
            this, &QueueManager::onWorkerProgress);
    connect(m_worker, &ConversionWorker::errorOccurred,
            this, &QueueManager::onWorkerError);
    connect(m_worker, &ConversionWorker::finished,
            this, &QueueManager::onWorkerFinished);
}

int QueueManager::addTask(const QString &inputPath, const QString &outputPath,
                           const OutputConfig &config)
{
    QWriteLocker lock(&m_lock);
    m_currentConfig = config;

    ConversionTask task;
    task.id = m_nextId++;
    task.inputPath = inputPath;
    task.outputPath = outputPath;
    task.status = TaskStatus::Pending;
    m_tasks.append(task);
    return task.id;
}

void QueueManager::removeTask(int taskId)
{
    QWriteLocker lock(&m_lock);
    m_tasks.erase(std::remove_if(m_tasks.begin(), m_tasks.end(),
        [taskId](const ConversionTask &t) { return t.id == taskId; }),
        m_tasks.end());
    if (m_currentIndex >= m_tasks.size()) {
        m_currentIndex = m_tasks.size() - 1;
    }
}

void QueueManager::clearTasks()
{
    cancel();
    QWriteLocker lock(&m_lock);
    m_tasks.clear();
    m_currentIndex = -1;
}

QList<ConversionTask> QueueManager::taskList() const
{
    QReadLocker lock(&m_lock);
    return m_tasks;
}

void QueueManager::start()
{
    {
        QWriteLocker lock(&m_lock);
        if (m_tasks.isEmpty()) return;
        m_state = QueueState::Running;
        m_currentIndex = 0;
        for (auto &t : m_tasks) {
            if (t.status == TaskStatus::Pending || t.status == TaskStatus::Cancelled)
                t.status = TaskStatus::Pending;
        }
    }
    emit stateChanged(QueueState::Running);
    processNextTask();
}

void QueueManager::pause()
{
    if (m_worker) m_worker->requestPause();
    {
        QWriteLocker lock(&m_lock);
        m_state = QueueState::Paused;
        if (m_currentIndex >= 0 && m_currentIndex < m_tasks.size()) {
            m_tasks[m_currentIndex].status = TaskStatus::Paused;
        }
    }
    emit stateChanged(QueueState::Paused);
}

void QueueManager::resume()
{
    if (m_worker) m_worker->requestResume();
    {
        QWriteLocker lock(&m_lock);
        m_state = QueueState::Running;
        if (m_currentIndex >= 0 && m_currentIndex < m_tasks.size()) {
            m_tasks[m_currentIndex].status = TaskStatus::Running;
        }
    }
    emit stateChanged(QueueState::Running);
}

void QueueManager::cancel()
{
    if (m_worker) m_worker->requestStop();
    {
        QWriteLocker lock(&m_lock);
        m_state = QueueState::Idle;
        for (int i = m_currentIndex + 1; i < m_tasks.size(); i++) {
            if (m_tasks[i].status == TaskStatus::Pending) {
                m_tasks[i].status = TaskStatus::Skipped;
                emit taskStatusChanged(m_tasks[i].id, TaskStatus::Skipped, "");
            }
        }
    }
    emit stateChanged(QueueState::Idle);
}

QueueState QueueManager::state() const
{
    QReadLocker lock(&m_lock);
    return m_state;
}

void QueueManager::onWorkerProgress(int percent)
{
    QWriteLocker lock(&m_lock);
    if (m_currentIndex >= 0 && m_currentIndex < m_tasks.size()) {
        m_tasks[m_currentIndex].progress = percent;
        emit taskProgressChanged(m_tasks[m_currentIndex].id, percent);
    }
}

void QueueManager::onWorkerError(QString message)
{
    QWriteLocker lock(&m_lock);
    if (m_currentIndex >= 0 && m_currentIndex < m_tasks.size()) {
        m_tasks[m_currentIndex].status = TaskStatus::Failed;
        m_tasks[m_currentIndex].errorMessage = message;
        emit taskStatusChanged(m_tasks[m_currentIndex].id, TaskStatus::Failed, message);
    }
}

void QueueManager::onWorkerFinished(bool success)
{
    {
        QWriteLocker lock(&m_lock);
        if (m_currentIndex >= 0 && m_currentIndex < m_tasks.size()) {
            auto &task = m_tasks[m_currentIndex];
            task.status = success ? TaskStatus::Success : TaskStatus::Failed;
            task.progress = success ? 100 : task.progress;
            emit taskStatusChanged(task.id, task.status, task.errorMessage);
        }
    }

    // Move to next task
    {
        QWriteLocker lock(&m_lock);
        m_currentIndex++;
        if (m_currentIndex >= m_tasks.size()) {
            m_state = QueueState::Idle;
            emit stateChanged(QueueState::Idle);
            emit allFinished();
            return;
        }
    }
    processNextTask();
}

void QueueManager::processNextTask()
{
    // Create a fresh worker (QThread can only be started once)
    setupWorker();

    ConversionTask task;
    {
        QReadLocker lock(&m_lock);
        if (m_currentIndex < 0 || m_currentIndex >= m_tasks.size()) return;
        task = m_tasks[m_currentIndex];
    }

    task.status = TaskStatus::Running;
    {
        QWriteLocker lock(&m_lock);
        m_tasks[m_currentIndex].status = TaskStatus::Running;
    }
    emit taskStatusChanged(task.id, TaskStatus::Running, "");

    m_worker->setup(task.inputPath, task.outputPath,
                    m_currentConfig.toFFConfig());
    m_worker->start();
}

ConversionTask* QueueManager::findTask(int taskId)
{
    for (auto &t : m_tasks) {
        if (t.id == taskId) return &t;
    }
    return nullptr;
}
