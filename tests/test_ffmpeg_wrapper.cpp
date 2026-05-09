#include <QTest>
#include <QString>
#include <QTemporaryFile>
#include <QDebug>

#include "ffmpeg/FFmpegConversion.h"

class TestFFmpegWrapper : public QObject
{
    Q_OBJECT

private slots:
    void testOpenInvalidFile()
    {
        char errbuf[512];
        FFRenderConfig cfg = {};
        FFConversionCtx *ctx = ff_convert_open(
            "nonexistent.mp4", "output.mp4",
            &cfg, errbuf, sizeof(errbuf));
        QVERIFY(ctx == nullptr);
        QVERIFY(strlen(errbuf) > 0);
    }

    void testConfigDefaults()
    {
        FFRenderConfig cfg = {};
        QCOMPARE(cfg.width, 0);
        QCOMPARE(cfg.height, 0);
        QCOMPARE(cfg.video_bitrate, 0);
    }

    void testProgressCallback()
    {
        int callCount = 0;
        auto cb = [](float percent, void *data) {
            Q_UNUSED(percent);
            int *count = static_cast<int*>(data);
            (*count)++;
            return 0;
        };
        int ret = cb(50.0f, &callCount);
        QCOMPARE(callCount, 1);
        QCOMPARE(ret, 0);
    }
};

QTEST_MAIN(TestFFmpegWrapper)
#include "test_ffmpeg_wrapper.moc"
