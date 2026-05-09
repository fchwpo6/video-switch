#include "ConversionWorker.h"
#include "ffmpeg/FFmpegConversion.h"
#include <QDebug>

ConversionWorker::ConversionWorker(QObject *parent)
    : QThread(parent) {}

ConversionWorker::~ConversionWorker()
{
    requestStop();
    wait(5000);
}

void ConversionWorker::setup(const QString &inputPath, const QString &outputPath,
                              const FFRenderConfig &config)
{
    m_inputPath = inputPath;
    m_outputPath = outputPath;
    m_config = config;
}

void ConversionWorker::requestStop()
{
    m_shouldStop.store(true);
    // Wake from potential pause
    {
        QMutexLocker lock(&m_pauseMutex);
        m_paused = false;
        m_pauseCond.wakeAll();
    }
}

void ConversionWorker::requestPause()
{
    QMutexLocker lock(&m_pauseMutex);
    m_paused = true;
}

void ConversionWorker::requestResume()
{
    QMutexLocker lock(&m_pauseMutex);
    m_paused = false;
    m_pauseCond.wakeAll();
}

int ConversionWorker::progressCallback(float percent, void *userdata)
{
    auto *self = static_cast<ConversionWorker*>(userdata);

    // Check pause
    {
        QMutexLocker lock(&self->m_pauseMutex);
        while (self->m_paused && !self->m_shouldStop.load()) {
            self->m_pauseCond.wait(&self->m_pauseMutex);
        }
    }

    emit self->progressChanged(static_cast<int>(percent));
    return self->m_shouldStop.load() ? 1 : 0;
}

void ConversionWorker::run()
{
    try {
        QByteArray inBytes = m_inputPath.toLocal8Bit();
        QByteArray outBytes = m_outputPath.toLocal8Bit();
        char errbuf[512] = {};

        FFConversionCtx *ctx = ff_convert_open(
            inBytes.constData(), outBytes.constData(),
            &m_config, errbuf, sizeof(errbuf));

        if (!ctx) {
            emit errorOccurred(QString::fromUtf8(errbuf));
            emit finished(false);
            return;
        }

        int ret = ff_convert_run(ctx, progressCallback, this);

        if (m_shouldStop.load()) {
            ff_convert_request_stop(ctx);
            emit finished(false);
        } else if (ret < 0) {
            emit errorOccurred(QString::fromUtf8(ff_convert_get_error(ctx)));
            emit finished(false);
        } else {
            emit progressChanged(100);
            emit finished(true);
        }

        ff_convert_close(ctx);

    } catch (const std::exception &e) {
        emit errorOccurred(QString("Unexpected error: %1").arg(e.what()));
        emit finished(false);
    } catch (...) {
        emit errorOccurred("Unknown error occurred during conversion");
        emit finished(false);
    }
}
