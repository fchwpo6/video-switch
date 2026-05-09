#include "MainWindow.h"
#include "ui/FileListPanel.h"
#include "ui/OutputConfigPanel.h"
#include "ui/EncodeParamsPanel.h"
#include "ui/ProgressPanel.h"
#include "core/ConversionTask.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QMenuBar>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_queueManager(new QueueManager(this))
{
    setupUI();
    loadStyleSheet();

    setWindowTitle("Video Switch");
    resize(900, 600);
    setMinimumSize(700, 480);
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUI()
{
    auto *central = new QWidget();
    setCentralWidget(central);
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(16, 12, 16, 12);
    mainLayout->setSpacing(12);

    // Splitter: left (files) | right (output + encode params)
    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(1);
    splitter->setStyleSheet("QSplitter::handle { background: #3e4451; }");

    m_filePanel = new FileListPanel();
    m_filePanel->setMinimumWidth(220);

    auto *rightPanel = new QWidget();
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(16, 0, 0, 0);
    rightLayout->setSpacing(12);

    m_outputPanel = new OutputConfigPanel();
    m_encodePanel = new EncodeParamsPanel();

    rightLayout->addWidget(m_outputPanel);
    rightLayout->addWidget(m_encodePanel);
    rightLayout->addStretch();

    splitter->addWidget(m_filePanel);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);

    mainLayout->addWidget(splitter, 1);

    // Progress panel at bottom
    m_progressPanel = new ProgressPanel();
    m_progressPanel->setQueueManager(m_queueManager);
    mainLayout->addWidget(m_progressPanel);

    // Connections
    connect(m_filePanel, &FileListPanel::fileAdded, this, &MainWindow::onFileAdded);
    connect(m_filePanel, &FileListPanel::filesCleared, this, &MainWindow::onFilesCleared);

    connect(m_progressPanel, &ProgressPanel::startRequested, this, &MainWindow::onStartConversion);
    connect(m_progressPanel, &ProgressPanel::pauseRequested, this, &MainWindow::onPauseConversion);
    connect(m_progressPanel, &ProgressPanel::resumeRequested, this, &MainWindow::onResumeConversion);
    connect(m_progressPanel, &ProgressPanel::cancelRequested, this, &MainWindow::onCancelConversion);

    connect(m_queueManager, &QueueManager::allFinished, this, &MainWindow::onQueueAllFinished);
    connect(m_queueManager, &QueueManager::taskProgressChanged, this,
            [this](int taskId, int percent) {
        m_filePanel->updateTaskStatus(taskId, static_cast<int>(TaskStatus::Running), percent, "");
    });
    connect(m_queueManager, &QueueManager::taskStatusChanged, this,
            [this](int taskId, TaskStatus status, QString error) {
        m_filePanel->updateTaskStatus(taskId, static_cast<int>(status), 100, error);
    });

    // Menu bar
    auto *fileMenu = menuBar()->addMenu("File");
    fileMenu->addAction("Exit", this, &QWidget::close, QKeySequence::Quit);

    auto *helpMenu = menuBar()->addMenu("Help");
    helpMenu->addAction("About", this, [this]() {
        QMessageBox::about(this, "About Video Switch",
            "Video Switch v1.0.0\nVideo Format Conversion Tool\nBuilt with Qt + FFmpeg");
    });
}

void MainWindow::loadStyleSheet()
{
    QFile f("resources/styles/default.qss");
    if (f.open(QFile::ReadOnly)) {
        qApp->setStyleSheet(f.readAll());
        f.close();
    }
}

void MainWindow::onFileAdded(const QString &filePath)
{
    Q_UNUSED(filePath);
    updateQueueInfo();
}

void MainWindow::onFilesCleared()
{
    m_queueManager->clearTasks();
    updateQueueInfo();
}

void MainWindow::onStartConversion()
{
    if (m_outputPanel->outputDir().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select an output directory first");
        return;
    }

    buildOutputPaths();
    m_queueManager->start();
}

void MainWindow::onPauseConversion()
{
    m_queueManager->pause();
}

void MainWindow::onResumeConversion()
{
    m_queueManager->resume();
}

void MainWindow::onCancelConversion()
{
    m_queueManager->cancel();
}

void MainWindow::onQueueAllFinished()
{
    QMessageBox::information(this, "Done", "All tasks completed!");
}

void MainWindow::buildOutputPaths()
{
    m_queueManager->clearTasks();

    OutputConfig config = m_encodePanel->getConfig();
    config.outputDir = m_outputPanel->outputDir();
    config.outputFormat = m_outputPanel->outputFormat();

    QStringList files = m_filePanel->files();
    for (const QString &f : files) {
        QFileInfo fi(f);
        QString outPath = config.outputDir + "/" + fi.completeBaseName() + "." + config.outputFormat;
        int taskId = m_queueManager->addTask(f, outPath, config);
        m_filePanel->updateTaskStatus(taskId, static_cast<int>(TaskStatus::Pending), 0, "");
    }

    updateQueueInfo();
}

void MainWindow::updateQueueInfo()
{
    auto tasks = m_queueManager->taskList();
    m_progressPanel->setQueueInfo(tasks.size(), 0);
}
