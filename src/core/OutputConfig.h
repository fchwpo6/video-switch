#ifndef OUTPUTCONFIG_H
#define OUTPUTCONFIG_H

#include "ffmpeg/FFmpegTypes.h"
#include <QString>
#include <QHash>

struct OutputConfig {
    QString outputDir;
    QString outputFormat;     // "mp4", "mkv", "avi", "mov", "webm", "gif"
    QString videoCodec;       // "h264", "hevc", "vp9", "mpeg4"
    QString audioCodec;       // "aac", "mp3", "opus"
    int width = 0;            // 0 = keep original
    int height = 0;
    int fps = 0;              // 0 = keep original
    int bitrate = 0;          // kbps, 0 = auto

    FFRenderConfig toFFConfig() const
    {
        static const QHash<QString, FFCodecFormat> vCodecMap = {
            {"h264",  FF_FMT_H264},
            {"hevc",  FF_FMT_HEVC},
            {"vp9",   FF_FMT_VP9},
            {"mpeg4", FF_FMT_MPEG4},
        };
        static const QHash<QString, FFCodecFormat> aCodecMap = {
            {"aac",  FF_FMT_AAC},
            {"mp3",  FF_FMT_MP3},
            {"opus", FF_FMT_OPUS},
        };
        static const QHash<QString, FFContainerFormat> contMap = {
            {"mp4",  FF_CONT_MP4},
            {"mkv",  FF_CONT_MKV},
            {"avi",  FF_CONT_AVI},
            {"mov",  FF_CONT_MOV},
            {"webm", FF_CONT_WEBM},
            {"gif",  FF_CONT_GIF},
        };

        FFRenderConfig c = {};
        c.width = width;
        c.height = height;
        c.fps_num = fps;
        c.fps_den = (fps > 0) ? 1 : 0;
        c.video_bitrate = bitrate * 1000LL;
        c.video_codec = vCodecMap.value(videoCodec, FF_FMT_H264);
        c.audio_codec = aCodecMap.value(audioCodec, FF_FMT_AAC);
        c.container = contMap.value(outputFormat, FF_CONT_MP4);
        return c;
    }
};

#endif
