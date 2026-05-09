#ifndef FFMPEG_TYPES_H
#define FFMPEG_TYPES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Supported output format IDs (mapped to AVCodecID in implementation) */
typedef enum {
    FF_FMT_H264 = 0,
    FF_FMT_HEVC,
    FF_FMT_VP9,
    FF_FMT_MPEG4,
    FF_FMT_AAC,
    FF_FMT_MP3,
    FF_FMT_OPUS,
    FF_FMT_COPY        /* stream copy (passthrough) */
} FFCodecFormat;

/* Container format */
typedef enum {
    FF_CONT_MP4 = 0,
    FF_CONT_MKV,
    FF_CONT_AVI,
    FF_CONT_MOV,
    FF_CONT_WEBM,
    FF_CONT_GIF
} FFContainerFormat;

typedef struct {
    int width;
    int height;
    int fps_num;
    int fps_den;
    int64_t video_bitrate;   /* 0 = auto */
    FFCodecFormat video_codec;
    FFCodecFormat audio_codec;
    FFContainerFormat container;
} FFRenderConfig;

/* Progress callback: return 0 to continue, non-zero to abort */
typedef int (*FFProgressFn)(float percent, void *userdata);

#ifdef __cplusplus
}
#endif

#endif
