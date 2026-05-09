#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "core/QueueManager.h"

class FileListPanel;
class OutputConfigPanel;
class EncodeParamsPanel;
class ProgressPanel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onStartConversion();
    void onPauseConversion();
    void onResumeConversion();
    void onCancelConversion();
    void onFileAdded(const QString &filePath);
    void onFilesCleared();
    void onQueueAllFinished();

private:
    FileListPanel *m_filePanel;
    OutputConfigPanel *m_outputPanel;
    EncodeParamsPanel *m_encodePanel;
    ProgressPanel *m_progressPanel;
    QueueManager *m_queueManager;

    void setupUI();
    void loadStyleSheet();
    void buildOutputPaths();
    void updateQueueInfo();
};

#endif
