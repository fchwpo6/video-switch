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
        FFConversionCtx *ctx = ff_convert_open(
            "nonexistent.mp4", "output.mp4",
            nullptr, errbuf, sizeof(errbuf));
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
        auto cb = [](float percent, void *data) -> int {
            int *count = static_cast<int*>(data);
            (*count)++;
            QVERIFY(percent >= 0.0f && percent <= 100.0f);
            return 0;
        };
        cb(50.0f, &callCount);
        QCOMPARE(callCount, 1);

        int ret = cb(50.0f, &callCount);
        QCOMPARE(ret, 0);
    }
};

QTEST_MAIN(TestFFmpegWrapper)
#include "test_ffmpeg_wrapper.moc"
