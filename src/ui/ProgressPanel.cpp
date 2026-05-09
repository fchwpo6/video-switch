#include "ProgressPanel.h"
#include <QHBoxLayout>
#include <QVBoxLayout>

ProgressPanel::ProgressPanel(QWidget *parent) : QWidget(parent)
{
    setupUI();
}

void ProgressPanel::setupUI()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    // Progress bar
    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(8);
    m_progressBar->setStyleSheet(
        "QProgressBar { background: #3e4451; border: none; border-radius: 4px; }"
        "QProgressBar::chunk { background: #61afef; border-radius: 4px; }"
    );
    layout->addWidget(m_progressBar);

    // Info row
    auto *infoLayout = new QHBoxLayout();
    infoLayout->setSpacing(16);

    m_taskLabel = new QLabel("Ready");
    m_taskLabel->setStyleSheet("color: #abb2bf; font-size: 11px;");

    m_statusLabel = new QLabel("");
    m_statusLabel->setStyleSheet("color: #5c6370; font-size: 11px;");

    m_queueInfoLabel = new QLabel("");
    m_queueInfoLabel->setStyleSheet("color: #5c6370; font-size: 11px;");

    infoLayout->addWidget(m_taskLabel, 1);
    infoLayout->addWidget(m_statusLabel);
    infoLayout->addWidget(m_queueInfoLabel);
    layout->addLayout(infoLayout);

    // Buttons
    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(8);

    QString btnStyle =
        "QPushButton { border: none; border-radius: 4px; padding: 8px 20px; font-size: 12px; }"
        "QPushButton:disabled { background: #3e4451; color: #5c6370; }";

    m_startBtn = new QPushButton("Start");
    m_startBtn->setStyleSheet(btnStyle + "QPushButton { background: #61afef; color: #282c34; }"
        "QPushButton:hover { background: #5294d4; }");

    m_pauseBtn = new QPushButton("Pause");
    m_pauseBtn->setEnabled(false);
    m_pauseBtn->setStyleSheet(btnStyle + "QPushButton { background: #e5c07b; color: #282c34; }"
        "QPushButton:hover { background: #d4b06a; }");

    m_cancelBtn = new QPushButton("Cancel");
    m_cancelBtn->setEnabled(false);
    m_cancelBtn->setStyleSheet(btnStyle + "QPushButton { background: #e06c75; color: #282c34; }"
        "QPushButton:hover { background: #cf5b66; }");

    connect(m_startBtn, &QPushButton::clicked, this, &ProgressPanel::startRequested);
    connect(m_pauseBtn, &QPushButton::clicked, this, [this]() {
        if (m_pauseBtn->text() == "Pause")
            emit pauseRequested();
        else
            emit resumeRequested();
    });
    connect(m_cancelBtn, &QPushButton::clicked, this, &ProgressPanel::cancelRequested);

    btnLayout->addStretch();
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_pauseBtn);
    btnLayout->addWidget(m_cancelBtn);
    layout->addLayout(btnLayout);
}

void ProgressPanel::setQueueManager(QueueManager *qm)
{
    connect(qm, &QueueManager::taskProgressChanged, this, &ProgressPanel::onTaskProgress);
    connect(qm, &QueueManager::taskStatusChanged, this, &ProgressPanel::onTaskStatusChanged);
    connect(qm, &QueueManager::stateChanged, this, &ProgressPanel::onStateChanged);
}

void ProgressPanel::setCurrentTask(const QString &taskName)
{
    m_taskLabel->setText(taskName);
}

void ProgressPanel::setQueueInfo(int total, int current)
{
    m_totalTasks = total;
    m_currentTask = current;
    m_queueInfoLabel->setText(QString("Queue: %1 files | Progress: %2/%3")
        .arg(total).arg(current).arg(total));
}

void ProgressPanel::onTaskProgress(int taskId, int percent)
{
    Q_UNUSED(taskId);
    m_progressBar->setValue(percent);
}

void ProgressPanel::onTaskStatusChanged(int taskId, TaskStatus status, const QString &error)
{
    Q_UNUSED(taskId);
    m_statusLabel->setText(ConversionTask::statusText(status));
    if (!error.isEmpty()) {
        m_statusLabel->setStyleSheet("color: #e06c75; font-size: 11px;");
    } else {
        m_statusLabel->setStyleSheet("color: #5c6370; font-size: 11px;");
    }
}

void ProgressPanel::onStateChanged(QueueState state)
{
    updateButtonStates(state);
}

void ProgressPanel::updateButtonStates(QueueState state)
{
    switch (state) {
        case QueueState::Idle:
            m_startBtn->setEnabled(true);
            m_pauseBtn->setEnabled(false);
            m_pauseBtn->setText("Pause");
            m_cancelBtn->setEnabled(false);
            break;
        case QueueState::Running:
            m_startBtn->setEnabled(false);
            m_pauseBtn->setEnabled(true);
            m_pauseBtn->setText("Pause");
            m_cancelBtn->setEnabled(true);
            break;
        case QueueState::Paused:
            m_startBtn->setEnabled(false);
            m_pauseBtn->setEnabled(true);
            m_pauseBtn->setText("Resume");
            m_cancelBtn->setEnabled(true);
            break;
    }
}
