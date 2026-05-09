#ifndef CONVERSIONWORKER_H
#define CONVERSIONWORKER_H

#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <atomic>

#include "ffmpeg/FFmpegTypes.h"

struct FFConversionCtx;

class ConversionWorker : public QThread
{
    Q_OBJECT

public:
    ConversionWorker(QObject *parent = nullptr);
    ~ConversionWorker() override;

    void setup(const QString &inputPath, const QString &outputPath,
               const FFRenderConfig &config);
    void requestStop();
    void requestPause();
    void requestResume();

signals:
    void progressChanged(int percent);
    void errorOccurred(QString message);
    void finished(bool success);

protected:
    void run() override;

private:
    QString m_inputPath;
    QString m_outputPath;
    FFRenderConfig m_config;
    std::atomic<bool> m_shouldStop{false};
    bool m_paused = false;
    QMutex m_pauseMutex;
    QWaitCondition m_pauseCond;

    static int progressCallback(float percent, void *userdata);
};

#endif
