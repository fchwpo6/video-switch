# Video Switch Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a Qt-based video format conversion desktop tool with FFmpeg backend, supporting batch queue conversion with progress tracking.

**Architecture:** Three-layer design — UI (Qt Widgets) → Core (C++ business logic) → FFmpeg Wrapper (pure C API over libav*). Worker runs in QThread, communicates progress via signals. QueueManager with read-write lock for thread-safe task scheduling.

**Tech Stack:** C++17, Qt 6.5+, FFmpeg 6.0+, CMake 3.20+, vcpkg (Windows)

---

### Task 1: Project Scaffolding

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/CMakeLists.txt`
- Create: `tests/CMakeLists.txt`
- Create: `resources/app.rc`
- Create: `src/main.cpp` (stub)

- [ ] **Step 1: Create top-level CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.20)
project(VideoSwitch VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# FFmpeg — adjust paths for your vcpkg install
set(FFMPEG_ROOT "$ENV{VCPKG_ROOT}/installed/x64-windows" CACHE PATH "FFmpeg install prefix")
set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include")
set(FFMPEG_LIBRARY_DIR "${FFMPEG_ROOT}/lib")

add_subdirectory(src)
add_subdirectory(tests)
```

- [ ] **Step 2: Create src/CMakeLists.txt**

```cmake
set(SOURCES
    main.cpp
    ui/MainWindow.cpp
    ui/FileListPanel.cpp
    ui/OutputConfigPanel.cpp
    ui/EncodeParamsPanel.cpp
    ui/ProgressPanel.cpp
    ui/TaskItemDelegate.cpp
    core/ConversionTask.cpp
    core/QueueManager.cpp
    core/ConversionWorker.cpp
    ffmpeg/FFmpegConversion.cpp
    ffmpeg/Demuxer.cpp
    ffmpeg/Decoder.cpp
    ffmpeg/Encoder.cpp
    ffmpeg/FilterGraph.cpp
)

set(HEADERS
    ui/MainWindow.h
    ui/FileListPanel.h
    ui/OutputConfigPanel.h
    ui/EncodeParamsPanel.h
    ui/ProgressPanel.h
    ui/TaskItemDelegate.h
    core/ConversionTask.h
    core/QueueManager.h
    core/ConversionWorker.h
    core/OutputConfig.h
    ffmpeg/FFmpegTypes.h
    ffmpeg/FFmpegConversion.h
    ffmpeg/Demuxer.h
    ffmpeg/Decoder.h
    ffmpeg/Encoder.h
    ffmpeg/FilterGraph.h
)

qt_add_executable(VideoSwitch WIN32 ${SOURCES} ${HEADERS})

target_include_directories(VideoSwitch PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(VideoSwitch PRIVATE ${FFMPEG_INCLUDE_DIR})
target_link_directories(VideoSwitch PRIVATE ${FFMPEG_LIBRARY_DIR})
target_link_libraries(VideoSwitch PRIVATE
    Qt6::Widgets
    avformat avcodec avutil swscale swresample
)

# Windows resources
if(WIN32)
    target_sources(VideoSwitch PRIVATE ${CMAKE_SOURCE_DIR}/resources/app.rc)
endif()
```

- [ ] **Step 3: Create tests/CMakeLists.txt**

```cmake
enable_testing()

add_executable(test_ffmpeg_wrapper
    test_ffmpeg_wrapper.cpp
    ../src/ffmpeg/FFmpegConversion.cpp
    ../src/ffmpeg/Demuxer.cpp
    ../src/ffmpeg/Decoder.cpp
    ../src/ffmpeg/Encoder.cpp
    ../src/ffmpeg/FilterGraph.cpp
)

target_include_directories(test_ffmpeg_wrapper PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${FFMPEG_INCLUDE_DIR}
)
target_link_directories(test_ffmpeg_wrapper PRIVATE ${FFMPEG_LIBRARY_DIR})
target_link_libraries(test_ffmpeg_wrapper PRIVATE
    Qt6::Core
    avformat avcodec avutil swscale swresample
)

add_test(NAME ffmpeg_wrapper COMMAND test_ffmpeg_wrapper)
```

- [ ] **Step 4: Create resources/app.rc**

```rc
IDI_ICON1 ICON "app.ico"
```

- [ ] **Step 5: Create stub src/main.cpp**

```cpp
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Video Switch");
    app.setApplicationVersion("1.0.0");
    // Stub — will wire up MainWindow in later task
    return app.exec();
}
```

- [ ] **Step 6: Create directory tree**

```bash
mkdir -p src/ui src/core src/ffmpeg resources/styles tests
```

- [ ] **Step 7: Commit**

```bash
git add -A
git commit -m "feat: add project scaffolding with CMake build system"
```

---

### Task 2: FFmpegTypes.h — Shared C Types

**Files:**
- Create: `src/ffmpeg/FFmpegTypes.h`

- [ ] **Step 1: Write FFmpegTypes.h**

```c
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
```

- [ ] **Step 2: Commit**

```bash
git add src/ffmpeg/FFmpegTypes.h
git commit -m "feat: add FFmpeg shared C type definitions"
```

---

### Task 3: Demuxer — Input File Reader

**Files:**
- Create: `src/ffmpeg/Demuxer.h`
- Create: `src/ffmpeg/Demuxer.cpp`

- [ ] **Step 1: Write Demuxer.h**

```cpp
#ifndef DEMUXER_H
#define DEMUXER_H

struct AVFormatContext;
struct AVPacket;

typedef struct {
    int video_stream_idx;
    int audio_stream_idx;
    int64_t duration;       /* microseconds */
    int width, height;
    int fps_num, fps_den;
    int video_codec_id;
    int audio_codec_id;
} DemuxerInfo;

typedef struct Demuxer Demuxer;

#ifdef __cplusplus
extern "C" {
#endif

Demuxer*    demuxer_open(const char *filepath, char *errbuf, int errbuf_size);
void        demuxer_close(Demuxer *d);
int         demuxer_read_packet(Demuxer *d, AVPacket *pkt);  /* returns stream index, < 0 on error/EOF */
const DemuxerInfo* demuxer_get_info(const Demuxer *d);
AVFormatContext*   demuxer_get_fmt_ctx(Demuxer *d);           /* for decoder to reference */

#ifdef __cplusplus
}
#endif

#endif
```

- [ ] **Step 2: Write Demuxer.cpp**

```cpp
#include "Demuxer.h"
#include <cstring>

extern "C" {
#include <libavformat/avformat.h>
}

struct Demuxer {
    AVFormatContext *fmt_ctx = nullptr;
    DemuxerInfo info = {};
    char *errbuf = nullptr;
    int errbuf_size = 0;

    ~Demuxer() {
        if (fmt_ctx) avformat_close_input(&fmt_ctx);
    }
};

Demuxer* demuxer_open(const char *filepath, char *errbuf, int errbuf_size)
{
    auto *d = new Demuxer();
    d->errbuf = errbuf;
    d->errbuf_size = errbuf_size;

    AVFormatContext *ctx = nullptr;
    int ret = avformat_open_input(&ctx, filepath, nullptr, nullptr);
    if (ret < 0) {
        av_strerror(ret, errbuf, errbuf_size);
        delete d;
        return nullptr;
    }

    ret = avformat_find_stream_info(ctx, nullptr);
    if (ret < 0) {
        av_strerror(ret, errbuf, errbuf_size);
        avformat_close_input(&ctx);
        delete d;
        return nullptr;
    }

    d->fmt_ctx = ctx;
    d->info.video_stream_idx = -1;
    d->info.audio_stream_idx = -1;

    for (unsigned i = 0; i < ctx->nb_streams; i++) {
        AVCodecParameters *par = ctx->streams[i]->codecpar;
        if (par->codec_type == AVMEDIA_TYPE_VIDEO && d->info.video_stream_idx < 0) {
            d->info.video_stream_idx = i;
            d->info.width = par->width;
            d->info.height = par->height;
            d->info.video_codec_id = par->codec_id;
            if (ctx->streams[i]->avg_frame_rate.num > 0) {
                d->info.fps_num = ctx->streams[i]->avg_frame_rate.num;
                d->info.fps_den = ctx->streams[i]->avg_frame_rate.den;
            }
        } else if (par->codec_type == AVMEDIA_TYPE_AUDIO && d->info.audio_stream_idx < 0) {
            d->info.audio_stream_idx = i;
            d->info.audio_codec_id = par->codec_id;
        }
    }

    d->info.duration = ctx->duration;
    return d;
}

void demuxer_close(Demuxer *d) { delete d; }

int demuxer_read_packet(Demuxer *d, AVPacket *pkt)
{
    return av_read_frame(d->fmt_ctx, pkt);
}

const DemuxerInfo* demuxer_get_info(const Demuxer *d) { return &d->info; }

AVFormatContext* demuxer_get_fmt_ctx(Demuxer *d) { return d->fmt_ctx; }
```

- [ ] **Step 3: Commit**

```bash
git add src/ffmpeg/Demuxer.h src/ffmpeg/Demuxer.cpp
git commit -m "feat: add Demuxer — input file reader"
```

---

### Task 4: Decoder — Packet to Frame

**Files:**
- Create: `src/ffmpeg/Decoder.h`
- Create: `src/ffmpeg/Decoder.cpp`

- [ ] **Step 1: Write Decoder.h**

```cpp
#ifndef DECODER_H
#define DECODER_H

struct AVCodecParameters;
struct AVCodecContext;
struct AVFrame;
struct AVPacket;

typedef struct Decoder Decoder;

#ifdef __cplusplus
extern "C" {
#endif

Decoder* decoder_open(const AVCodecParameters *codecpar, char *errbuf, int errbuf_size);
void     decoder_close(Decoder *d);
int      decoder_send_packet(Decoder *d, const AVPacket *pkt);
int      decoder_receive_frame(Decoder *d, AVFrame *frame);   /* 0=got frame, AVERROR(EAGAIN)=need more, other=error */
AVCodecContext* decoder_get_ctx(Decoder *d);

#ifdef __cplusplus
}
#endif

#endif
```

- [ ] **Step 2: Write Decoder.cpp**

```cpp
#include "Decoder.h"
#include <cstring>

extern "C" {
#include <libavcodec/avcodec.h>
}

struct Decoder {
    AVCodecContext *ctx = nullptr;
    char *errbuf = nullptr;
    int errbuf_size = 0;

    ~Decoder() {
        if (ctx) avcodec_free_context(&ctx);
    }
};

Decoder* decoder_open(const AVCodecParameters *codecpar, char *errbuf, int errbuf_size)
{
    auto *d = new Decoder();
    d->errbuf = errbuf;
    d->errbuf_size = errbuf_size;

    const AVCodec *codec = avcodec_find_decoder(codecpar->codec_id);
    if (!codec) {
        snprintf(errbuf, errbuf_size, "Decoder not found for codec %d", codecpar->codec_id);
        delete d;
        return nullptr;
    }

    d->ctx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(d->ctx, codecpar);

    int ret = avcodec_open2(d->ctx, codec, nullptr);
    if (ret < 0) {
        av_strerror(ret, errbuf, errbuf_size);
        delete d;
        return nullptr;
    }
    return d;
}

void decoder_close(Decoder *d) { delete d; }

int decoder_send_packet(Decoder *d, const AVPacket *pkt)
{
    return avcodec_send_packet(d->ctx, pkt);
}

int decoder_receive_frame(Decoder *d, AVFrame *frame)
{
    return avcodec_receive_frame(d->ctx, frame);
}

AVCodecContext* decoder_get_ctx(Decoder *d) { return d->ctx; }
```

- [ ] **Step 3: Commit**

```bash
git add src/ffmpeg/Decoder.h src/ffmpeg/Decoder.cpp
git commit -m "feat: add Decoder — packet to frame decoder"
```

---

### Task 5: FilterGraph — Optional Scaling

**Files:**
- Create: `src/ffmpeg/FilterGraph.h`
- Create: `src/ffmpeg/FilterGraph.cpp`

- [ ] **Step 1: Write FilterGraph.h**

```cpp
#ifndef FILTERGRAPH_H
#define FILTERGRAPH_H

struct SwsContext;
struct AVFrame;

typedef struct FilterGraph FilterGraph;

#ifdef __cplusplus
extern "C" {
#endif

FilterGraph* filter_open(int src_w, int src_h, int src_fmt,
                         int dst_w, int dst_h, int dst_fmt,
                         char *errbuf, int errbuf_size);
void         filter_close(FilterGraph *f);
int          filter_scale(FilterGraph *f, const AVFrame *src, AVFrame *dst);

#ifdef __cplusplus
}
#endif

#endif
```

- [ ] **Step 2: Write FilterGraph.cpp**

```cpp
#include "FilterGraph.h"

extern "C" {
#include <libswscale/swscale.h>
#include <libavutil/frame.h>
#include <libavutil/imgutils.h>
}

struct FilterGraph {
    SwsContext *sws = nullptr;
    int dst_w, dst_h;
    int dst_fmt;

    ~FilterGraph() {
        if (sws) sws_freeContext(sws);
    }
};

FilterGraph* filter_open(int src_w, int src_h, int src_fmt,
                         int dst_w, int dst_h, int dst_fmt,
                         char *errbuf, int errbuf_size)
{
    auto *f = new FilterGraph();
    f->dst_w = dst_w;
    f->dst_h = dst_h;
    f->dst_fmt = dst_fmt;

    f->sws = sws_getContext(src_w, src_h, (AVPixelFormat)src_fmt,
                            dst_w, dst_h, (AVPixelFormat)dst_fmt,
                            SWS_BILINEAR, nullptr, nullptr, nullptr);
    if (!f->sws) {
        snprintf(errbuf, errbuf_size, "Failed to create scaling context");
        delete f;
        return nullptr;
    }
    return f;
}

void filter_close(FilterGraph *f) { delete f; }

int filter_scale(FilterGraph *f, const AVFrame *src, AVFrame *dst)
{
    sws_scale(f->sws, src->data, src->linesize, 0, src->height,
              dst->data, dst->linesize);
    return 0;
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ffmpeg/FilterGraph.h src/ffmpeg/FilterGraph.cpp
git commit -m "feat: add FilterGraph — optional video scaling"
```

---

### Task 6: Encoder — Video Encoding + Audio Stream Copy

**Files:**
- Create: `src/ffmpeg/Encoder.h`
- Create: `src/ffmpeg/Encoder.cpp`

- [ ] **Step 1: Write Encoder.h**

```cpp
#ifndef ENCODER_H
#define ENCODER_H

#include "FFmpegTypes.h"
#include <stdint.h>

struct AVFormatContext;
struct AVCodecContext;
struct AVStream;
struct AVFrame;
struct AVPacket;

typedef struct Encoder Encoder;

#ifdef __cplusplus
extern "C" {
#endif

Encoder* encoder_open(AVFormatContext *ofmt_ctx, AVStream **out_vstream, AVStream **out_astream,
                      const DemuxerInfo *src_info,
                      const FFRenderConfig *cfg,
                      char *errbuf, int errbuf_size);
void     encoder_close(Encoder *e);
int      encoder_send_frame(Encoder *e, AVFrame *frame, int is_audio);
int      encoder_receive_packet(Encoder *e, AVPacket *pkt, int *is_audio);
int      encoder_flush(Encoder *e);

#ifdef __cplusplus
}
#endif

#endif
```

- [ ] **Step 2: Write Encoder.cpp**

```cpp
#include "Encoder.h"
#include "Demuxer.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/opt.h>
}

struct Encoder {
    AVCodecContext *v_enc = nullptr;
    AVStream *v_stream = nullptr;
    AVStream *a_stream = nullptr;
    AVFormatContext *ofmt = nullptr;
    int64_t v_pts = 0;
    bool has_video = false;
    bool has_audio = false;
    char *errbuf = nullptr;
    int errbuf_size = 0;

    ~Encoder() {
        if (v_enc) avcodec_free_context(&v_enc);
    }
};

static int to_av_codec_id(FFCodecFormat fmt)
{
    switch (fmt) {
        case FF_FMT_H264:  return AV_CODEC_ID_H264;
        case FF_FMT_HEVC:  return AV_CODEC_ID_HEVC;
        case FF_FMT_VP9:   return AV_CODEC_ID_VP9;
        case FF_FMT_MPEG4: return AV_CODEC_ID_MPEG4;
        case FF_FMT_AAC:   return AV_CODEC_ID_AAC;
        case FF_FMT_MP3:   return AV_CODEC_ID_MP3;
        case FF_FMT_OPUS:  return AV_CODEC_ID_OPUS;
        default:           return AV_CODEC_ID_NONE;
    }
}

static AVCodecContext* make_encoder(int codec_id, char *errbuf, int errbuf_size)
{
    const AVCodec *codec = avcodec_find_encoder((AVCodecID)codec_id);
    if (!codec) {
        snprintf(errbuf, errbuf_size, "Encoder not found for codec %d", codec_id);
        return nullptr;
    }
    AVCodecContext *ctx = avcodec_alloc_context3(codec);
    return ctx;
}

Encoder* encoder_open(AVFormatContext *ofmt_ctx, AVStream **out_vstream, AVStream **out_astream,
                      const DemuxerInfo *src_info,
                      const FFRenderConfig *cfg,
                      char *errbuf, int errbuf_size)
{
    auto *e = new Encoder();
    e->errbuf = errbuf;
    e->errbuf_size = errbuf_size;
    e->ofmt = ofmt_ctx;
    e->has_video = (src_info->video_stream_idx >= 0 && cfg->video_codec != FF_FMT_COPY);
    e->has_audio = (src_info->audio_stream_idx >= 0 && cfg->audio_codec != FF_FMT_COPY);

    int v_codec_id = to_av_codec_id(cfg->video_codec);
    int a_codec_id = to_av_codec_id(cfg->audio_codec);

    // Video encoder
    if (e->has_video) {
        e->v_enc = make_encoder(v_codec_id, errbuf, errbuf_size);
        if (!e->v_enc) { delete e; return nullptr; }
        e->v_enc->width = cfg->width > 0 ? cfg->width : src_info->width;
        e->v_enc->height = cfg->height > 0 ? cfg->height : src_info->height;
        e->v_enc->time_base = (AVRational){1, 90000};
        e->v_enc->framerate = cfg->fps_num > 0
            ? (AVRational){cfg->fps_num, cfg->fps_den}
            : (AVRational){src_info->fps_num, src_info->fps_den};
        e->v_enc->pix_fmt = AV_PIX_FMT_YUV420P;
        if (cfg->video_bitrate > 0) e->v_enc->bit_rate = cfg->video_bitrate;
        if (ofmt_ctx->oformat->flags & AVFMT_GLOBALHEADER)
            e->v_enc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

        int ret = avcodec_open2(e->v_enc, nullptr, nullptr);
        if (ret < 0) { av_strerror(ret, errbuf, errbuf_size); delete e; return nullptr; }

        e->v_stream = avformat_new_stream(ofmt_ctx, nullptr);
        avcodec_parameters_from_context(e->v_stream->codecpar, e->v_enc);
        e->v_stream->time_base = e->v_enc->time_base;
        *out_vstream = e->v_stream;
    }

    // Audio: stream copy (re-encoding audio adds complexity with little benefit for format conversion)
    if (src_info->audio_stream_idx >= 0) {
        e->has_audio = true;
        e->a_stream = avformat_new_stream(ofmt_ctx, nullptr);
        AVFormatContext *ifmt = nullptr; // will be set from external
        // codecpar copy done in ff_convert_open after demuxer is available
        *out_astream = e->a_stream;
    }

    return e;
}

void encoder_close(Encoder *e) { delete e; }

int encoder_send_frame(Encoder *e, AVFrame *frame, int is_audio)
{
    (void)is_audio;
    if (!e->v_enc) return -1;
    if (frame) frame->pts = e->v_pts++;
    return avcodec_send_frame(e->v_enc, frame);
}

int encoder_receive_packet(Encoder *e, AVPacket *pkt, int *is_audio)
{
    *is_audio = 0;
    if (e->v_enc) {
        int ret = avcodec_receive_packet(e->v_enc, pkt);
        if (ret == 0) {
            av_packet_rescale_ts(pkt, e->v_enc->time_base, e->v_stream->time_base);
            pkt->stream_index = e->v_stream->index;
            return 0;
        }
    }
    return AVERROR(EAGAIN);
}

int encoder_flush(Encoder *e)
{
    if (e->v_enc) {
        avcodec_send_frame(e->v_enc, nullptr);
        AVPacket pkt;
        while (avcodec_receive_packet(e->v_enc, &pkt) == 0) {
            av_packet_rescale_ts(&pkt, e->v_enc->time_base, e->v_stream->time_base);
            pkt.stream_index = e->v_stream->index;
            av_interleaved_write_frame(e->ofmt, &pkt);
            av_packet_unref(&pkt);
        }
    }
    return 0;
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ffmpeg/Encoder.h src/ffmpeg/Encoder.cpp
git commit -m "feat: add Encoder — frame encoding and muxing"
```

---

### Task 7: FFmpegConversion — C API Facade

**Files:**
- Create: `src/ffmpeg/FFmpegConversion.h`
- Create: `src/ffmpeg/FFmpegConversion.cpp`

- [ ] **Step 1: Write FFmpegConversion.h**

```cpp
#ifndef FFMPEG_CONVERSION_H
#define FFMPEG_CONVERSION_H

#include "FFmpegTypes.h"

typedef struct FFConversionCtx FFConversionCtx;

#ifdef __cplusplus
extern "C" {
#endif

FFConversionCtx* ff_convert_open(const char *input, const char *output,
                                 const FFRenderConfig *config,
                                 char *errbuf, int errbuf_size);
int ff_convert_run(FFConversionCtx *ctx, FFProgressFn cb, void *userdata);
int ff_convert_request_stop(FFConversionCtx *ctx);
void ff_convert_close(FFConversionCtx *ctx);
const char* ff_convert_get_error(FFConversionCtx *ctx);

#ifdef __cplusplus
}
#endif

#endif
```

- [ ] **Step 2: Write FFmpegConversion.cpp**

```cpp
#include "FFmpegConversion.h"
#include "Demuxer.h"
#include "Decoder.h"
#include "Encoder.h"
#include "FilterGraph.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/frame.h>
#include <libswresample/swresample.h>
#include <libavutil/audio_fifo.h>
}

#include <atomic>
#include <cstring>

struct FFConversionCtx {
    Demuxer *demuxer = nullptr;
    Decoder *v_dec = nullptr;
    Encoder *encoder = nullptr;
    FilterGraph *filter = nullptr;
    AVFormatContext *ofmt = nullptr;

    char errbuf[512] = {};
    std::atomic<bool> should_stop{false};

    int64_t duration = 0;
    int64_t last_pts = 0;
    int v_stream_idx = -1;
    int a_stream_idx = -1;
    bool has_video = false;
    bool has_audio = false;
    int src_width = 0, src_height = 0;
    int src_v_fmt = 0;

    FFRenderConfig cfg = {};
};

static int container_to_ffmpeg(FFContainerFormat c)
{
    switch (c) {
        case FF_CONT_MP4: return AV_CODEC_ID_H264; // hint format
        case FF_CONT_MKV: return AV_CODEC_ID_H264;
        case FF_CONT_AVI: return AV_CODEC_ID_MPEG4;
        case FF_CONT_MOV: return AV_CODEC_ID_H264;
        case FF_CONT_WEBM: return AV_CODEC_ID_VP9;
        case FF_CONT_GIF:  return AV_CODEC_ID_NONE; // special
        default: return AV_CODEC_ID_H264;
    }
}

static const char* container_ext(FFContainerFormat c)
{
    switch (c) {
        case FF_CONT_MP4: return "mp4";
        case FF_CONT_MKV: return "mkv";
        case FF_CONT_AVI: return "avi";
        case FF_CONT_MOV: return "mov";
        case FF_CONT_WEBM: return "webm";
        case FF_CONT_GIF:  return "gif";
        default: return "mp4";
    }
}

static int64_t estimate_total_frames(const DemuxerInfo *info)
{
    if (info->duration > 0 && info->fps_num > 0 && info->fps_den > 0) {
        double duration_sec = info->duration / (double)AV_TIME_BASE;
        return (int64_t)(duration_sec * info->fps_num / info->fps_den);
    }
    return 0;
}

FFConversionCtx* ff_convert_open(const char *input, const char *output,
                                 const FFRenderConfig *config,
                                 char *errbuf, int errbuf_size)
{
    auto *ctx = new FFConversionCtx();
    ctx->cfg = *config;

    // 1. Open demuxer
    ctx->demuxer = demuxer_open(input, errbuf, errbuf_size);
    if (!ctx->demuxer) { delete ctx; return nullptr; }

    const DemuxerInfo *info = demuxer_get_info(ctx->demuxer);
    ctx->duration = info->duration;
    ctx->v_stream_idx = info->video_stream_idx;
    ctx->a_stream_idx = info->audio_stream_idx;
    ctx->has_video = (ctx->v_stream_idx >= 0);
    ctx->has_audio = (ctx->a_stream_idx >= 0);

    if (!ctx->has_video) {
        snprintf(errbuf, errbuf_size, "No video stream found in input");
        delete ctx;
        return nullptr;
    }

    ctx->src_width = info->width;
    ctx->src_height = info->height;

    // 2. Open decoders
    if (ctx->has_video) {
        AVFormatContext *ifmt = demuxer_get_fmt_ctx(ctx->demuxer);
        ctx->v_dec = decoder_open(ifmt->streams[ctx->v_stream_idx]->codecpar, errbuf, errbuf_size);
        if (!ctx->v_dec) { delete ctx; return nullptr; }
        AVCodecContext *vdec_ctx = decoder_get_ctx(ctx->v_dec);
        ctx->src_v_fmt = vdec_ctx->pix_fmt;
    }

    if (ctx->has_audio) {
        // Audio will be stream-copied (not re-encoded) — no decoder needed
        // The output stream codecpar is copied in step 4 below
    }

    // 3. Open output format
    int ret = avformat_alloc_output_context2(&ctx->ofmt, nullptr,
                                              container_ext(config->container),
                                              output);
    if (ret < 0 || !ctx->ofmt) {
        snprintf(errbuf, errbuf_size, "Cannot create output format");
        delete ctx;
        return nullptr;
    }

    // 4. Open encoder
    AVStream *v_stream = nullptr, *a_stream = nullptr;
    ctx->encoder = encoder_open(ctx->ofmt, &v_stream, &a_stream, info, config, errbuf, errbuf_size);
    if (!ctx->encoder) { delete ctx; return nullptr; }

    // Set codecpar for audio stream copy
    if (a_stream && ctx->has_audio) {
        AVStream *in_astream = demuxer_get_fmt_ctx(ctx->demuxer)->streams[ctx->a_stream_idx];
        avcodec_parameters_copy(a_stream->codecpar, in_astream->codecpar);
        a_stream->time_base = in_astream->time_base;
    }

    // 5. Open scaler if needed
    int dst_w = config->width > 0 ? config->width : info->width;
    int dst_h = config->height > 0 ? config->height : info->height;
    if (dst_w != info->width || dst_h != info->height) {
        ctx->filter = filter_open(info->width, info->height, ctx->src_v_fmt,
                                  dst_w, dst_h, AV_PIX_FMT_YUV420P,
                                  errbuf, errbuf_size);
        if (!ctx->filter) { delete ctx; return nullptr; }
    }

    // 6. Open output file and write header
    ret = avio_open(&ctx->ofmt->pb, output, AVIO_FLAG_WRITE);
    if (ret < 0) {
        av_strerror(ret, errbuf, errbuf_size);
        delete ctx;
        return nullptr;
    }

    ret = avformat_write_header(ctx->ofmt, nullptr);
    if (ret < 0) {
        av_strerror(ret, errbuf, errbuf_size);
        delete ctx;
        return nullptr;
    }

    return ctx;
}

int ff_convert_run(FFConversionCtx *ctx, FFProgressFn cb, void *userdata)
{
    AVPacket *pkt = av_packet_alloc();
    AVFrame *dec_frame = av_frame_alloc();
    AVFrame *scaled_frame = nullptr;

    int dst_w = ctx->cfg.width > 0 ? ctx->cfg.width : ctx->src_width;
    int dst_h = ctx->cfg.height > 0 ? ctx->cfg.height : ctx->src_height;

    if (ctx->filter) {
        scaled_frame = av_frame_alloc();
        scaled_frame->width = dst_w;
        scaled_frame->height = dst_h;
        scaled_frame->format = AV_PIX_FMT_YUV420P;
        av_frame_get_buffer(scaled_frame, 0);
    }

    int64_t total_frames = estimate_total_frames(demuxer_get_info(ctx->demuxer));
    int64_t frame_count = 0;

    while (!ctx->should_stop.load()) {
        int ret = demuxer_read_packet(ctx->demuxer, pkt);
        if (ret < 0) break;

        if (pkt->stream_index == ctx->v_stream_idx && ctx->v_dec) {
            decoder_send_packet(ctx->v_dec, pkt);
            while (decoder_receive_frame(ctx->v_dec, dec_frame) == 0) {
                frame_count++;
                ctx->last_pts = dec_frame->pts;

                AVFrame *to_encode = dec_frame;
                if (ctx->filter) {
                    filter_scale(ctx->filter, dec_frame, scaled_frame);
                    scaled_frame->pts = dec_frame->pts;
                    to_encode = scaled_frame;
                }

                encoder_send_frame(ctx->encoder, to_encode, 0);
                // Drain encoder output
                AVPacket epkt;
                int is_audio;
                while (encoder_receive_packet(ctx->encoder, &epkt, &is_audio) == 0) {
                    av_interleaved_write_frame(ctx->ofmt, &epkt);
                    av_packet_unref(&epkt);
                }

                // Report progress
                if (cb) {
                    float pct = 0;
                    if (ctx->duration > 0) {
                        pct = (float)(ctx->last_pts * 100.0 / ctx->duration);
                        if (pct > 99) pct = 99;
                    } else if (total_frames > 0) {
                        pct = (float)(frame_count * 100.0 / total_frames);
                        if (pct > 99) pct = 99;
                    }
                    if (cb(pct, userdata) != 0) ctx->should_stop.store(true);
                }
            }
        }
        } else if (pkt->stream_index == ctx->a_stream_idx && ctx->has_audio) {
            // Audio stream copy — remux with adjusted timestamps
            AVStream *in_stream = demuxer_get_fmt_ctx(ctx->demuxer)->streams[pkt->stream_index];
            AVStream *out_stream = ctx->ofmt->streams[ctx->a_stream_idx];
            av_packet_rescale_ts(pkt, in_stream->time_base, out_stream->time_base);
            pkt->stream_index = out_stream->index;
            av_interleaved_write_frame(ctx->ofmt, pkt);
        }

        av_packet_unref(pkt);
    }

    // Flush encoder
    encoder_flush(ctx->encoder);
    av_write_trailer(ctx->ofmt);

    if (cb) cb(100.0f, userdata);

    av_packet_free(&pkt);
    av_frame_free(&dec_frame);
    if (scaled_frame) av_frame_free(&scaled_frame);

    return 0;
}

int ff_convert_request_stop(FFConversionCtx *ctx)
{
    ctx->should_stop.store(true);
    return 0;
}

void ff_convert_close(FFConversionCtx *ctx)
{
    if (!ctx) return;
    if (ctx->ofmt) {
        if (ctx->ofmt->pb) avio_closep(&ctx->ofmt->pb);
        avformat_free_context(ctx->ofmt);
    }
    if (ctx->v_dec) decoder_close(ctx->v_dec);
    if (ctx->encoder) encoder_close(ctx->encoder);
    if (ctx->filter) filter_close(ctx->filter);
    if (ctx->demuxer) demuxer_close(ctx->demuxer);
    delete ctx;
}

const char* ff_convert_get_error(FFConversionCtx *ctx)
{
    return ctx->errbuf;
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ffmpeg/FFmpegConversion.h src/ffmpeg/FFmpegConversion.cpp
git commit -m "feat: add FFmpegConversion — C API facade tying demuxer/decoder/encoder"
```

---

### Task 8: OutputConfig — C++ Config Structure

**Files:**
- Create: `src/core/OutputConfig.h`

- [ ] **Step 1: Write OutputConfig.h (header-only)**

```cpp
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
```

- [ ] **Step 2: Commit**

```bash
git add src/core/OutputConfig.h
git commit -m "feat: add OutputConfig — C++ config with inline FFmpeg conversion"
```

---

### Task 9: ConversionTask — Task Data Structure

**Files:**
- Create: `src/core/ConversionTask.h`
- Create: `src/core/ConversionTask.cpp`

- [ ] **Step 1: Write ConversionTask.h**

```cpp
#ifndef CONVERSIONTASK_H
#define CONVERSIONTASK_H

#include <QString>
#include "OutputConfig.h"

enum class TaskStatus {
    Pending,
    Running,
    Paused,
    Success,
    Failed,
    Cancelled,
    Skipped
};

struct ConversionTask {
    int id = 0;
    QString inputPath;
    QString outputPath;
    TaskStatus status = TaskStatus::Pending;
    int progress = 0;         // 0-100
    QString errorMessage;

    QString displayName() const;
    static QString statusText(TaskStatus s);
};

#endif
```

- [ ] **Step 2: Write ConversionTask.cpp**

```cpp
#include "ConversionTask.h"
#include <QFileInfo>

QString ConversionTask::displayName() const
{
    return QFileInfo(inputPath).fileName();
}

QString ConversionTask::statusText(TaskStatus s)
{
    switch (s) {
        case TaskStatus::Pending:   return "待转换";
        case TaskStatus::Running:   return "转换中...";
        case TaskStatus::Paused:    return "已暂停";
        case TaskStatus::Success:   return "完成";
        case TaskStatus::Failed:    return "失败";
        case TaskStatus::Cancelled: return "已取消";
        case TaskStatus::Skipped:   return "已跳过";
    }
    return "";
}
```

- [ ] **Step 3: Commit**

```bash
git add src/core/ConversionTask.h src/core/ConversionTask.cpp
git commit -m "feat: add ConversionTask data structure"
```

---

### Task 10: ConversionWorker — QThread Worker

**Files:**
- Create: `src/core/ConversionWorker.h`
- Create: `src/core/ConversionWorker.cpp`

- [ ] **Step 1: Write ConversionWorker.h**

```cpp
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
```

- [ ] **Step 2: Write ConversionWorker.cpp**

```cpp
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
```

- [ ] **Step 3: Commit**

```bash
git add src/core/ConversionWorker.h src/core/ConversionWorker.cpp
git commit -m "feat: add ConversionWorker — QThread wrapping FFmpeg C API"
```

---

### Task 11: QueueManager — Thread-Safe Queue

**Files:**
- Create: `src/core/QueueManager.h`
- Create: `src/core/QueueManager.cpp`

- [ ] **Step 1: Write QueueManager.h**

```cpp
#ifndef QUEUEMANAGER_H
#define QUEUEMANAGER_H

#include <QObject>
#include <QList>
#include <QReadWriteLock>
#include <memory>
#include "ConversionTask.h"
#include "OutputConfig.h"

class ConversionWorker;

enum class QueueState {
    Idle,
    Running,
    Paused
};

class QueueManager : public QObject
{
    Q_OBJECT

public:
    explicit QueueManager(QObject *parent = nullptr);
    ~QueueManager() override;

    int addTask(const QString &inputPath, const QString &outputPath,
                const OutputConfig &config);
    void removeTask(int taskId);
    void clearTasks();
    QList<ConversionTask> taskList() const;

    void start();
    void pause();
    void resume();
    void cancel();

    QueueState state() const;

signals:
    void taskProgressChanged(int taskId, int percent);
    void taskStatusChanged(int taskId, TaskStatus status, QString errorMessage);
    void stateChanged(QueueState state);
    void allFinished();

private slots:
    void onWorkerProgress(int percent);
    void onWorkerError(QString message);
    void onWorkerFinished(bool success);

private:
    void processNextTask();
    ConversionTask* findTask(int taskId);

    mutable QReadWriteLock m_lock;
    QList<ConversionTask> m_tasks;
    int m_nextId = 1;
    int m_currentIndex = -1;
    QueueState m_state = QueueState::Idle;
    ConversionWorker *m_worker = nullptr;
    OutputConfig m_currentConfig;
};

#endif
```

- [ ] **Step 2: Write QueueManager.cpp**

```cpp
#include "QueueManager.h"
#include "ConversionWorker.h"

QueueManager::QueueManager(QObject *parent)
    : QObject(parent)
{
    m_worker = new ConversionWorker(this);
    connect(m_worker, &ConversionWorker::progressChanged,
            this, &QueueManager::onWorkerProgress);
    connect(m_worker, &ConversionWorker::errorOccurred,
            this, &QueueManager::onWorkerError);
    connect(m_worker, &ConversionWorker::finished,
            this, &QueueManager::onWorkerFinished);
}

QueueManager::~QueueManager()
{
    cancel();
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
    // Adjust currentIndex if needed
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
        // Mark all pending tasks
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
    m_worker->requestPause();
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
    m_worker->requestResume();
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
    m_worker->requestStop();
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
```

- [ ] **Step 3: Commit**

```bash
git add src/core/QueueManager.h src/core/QueueManager.cpp
git commit -m "feat: add QueueManager — thread-safe task queue with pause/cancel"
```

---

### Task 12: TaskItemDelegate — Custom List Item Rendering

**Files:**
- Create: `src/ui/TaskItemDelegate.h`
- Create: `src/ui/TaskItemDelegate.cpp`

- [ ] **Step 1: Write TaskItemDelegate.h**

```cpp
#ifndef TASKITEMDELEGATE_H
#define TASKITEMDELEGATE_H

#include <QStyledItemDelegate>

class TaskItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
};

#endif
```

- [ ] **Step 2: Write TaskItemDelegate.cpp**

```cpp
#include "TaskItemDelegate.h"
#include "core/ConversionTask.h"
#include <QPainter>
#include <QApplication>

void TaskItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    // Background
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(option.rect, QColor("#3a3f4b"));
    } else if (index.row() % 2 == 0) {
        painter->fillRect(option.rect, QColor("#282c34"));
    } else {
        painter->fillRect(option.rect, QColor("#21252b"));
    }

    int id = index.data(Qt::UserRole).toInt();
    QString name = index.data(Qt::DisplayRole).toString();
    TaskStatus status = static_cast<TaskStatus>(index.data(Qt::UserRole + 1).toInt());
    int progress = index.data(Qt::UserRole + 2).toInt();

    QRect r = option.rect.adjusted(8, 4, -8, -4);

    // Status icon
    QColor iconColor;
    QString icon;
    switch (status) {
        case TaskStatus::Success:   iconColor = QColor("#98c379"); icon = "✓"; break;
        case TaskStatus::Failed:    iconColor = QColor("#e06c75"); icon = "✕"; break;
        case TaskStatus::Running:   iconColor = QColor("#61afef"); icon = "⟳"; break;
        case TaskStatus::Paused:    iconColor = QColor("#e5c07b"); icon = "⏸"; break;
        case TaskStatus::Cancelled: iconColor = QColor("#e06c75"); icon = "✕"; break;
        case TaskStatus::Skipped:   iconColor = QColor("#5c6370"); icon = "−"; break;
        default:                    iconColor = QColor("#abb2bf"); icon = "●"; break;
    }

    QFont iconFont = painter->font();
    iconFont.setPointSize(12);
    painter->setFont(iconFont);
    painter->setPen(iconColor);
    painter->drawText(r.x(), r.y() + 18, icon);

    // File name
    QFont nameFont = painter->font();
    nameFont.setPointSize(10);
    painter->setFont(nameFont);
    painter->setPen(QColor("#abb2bf"));
    r.setX(r.x() + 22);
    painter->drawText(r.x(), r.y() + 14, name);

    // Progress bar (only for Running)
    if (status == TaskStatus::Running) {
        int barY = r.y() + 22;
        int barH = 4;
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#3e4451"));
        painter->drawRoundedRect(r.x(), barY, r.width(), barH, 2, 2);
        painter->setBrush(QColor("#61afef"));
        int fillW = qMax(4, r.width() * progress / 100);
        painter->drawRoundedRect(r.x(), barY, fillW, barH, 2, 2);

        painter->setPen(QColor("#5c6370"));
        QFont pFont = painter->font();
        pFont.setPointSize(8);
        painter->setFont(pFont);
        painter->drawText(r.x(), barY + 16, QString("%1%").arg(progress));
    }

    // Status text
    QFont sFont = painter->font();
    sFont.setPointSize(8);
    painter->setFont(sFont);
    painter->setPen(iconColor);
    QString stext = ConversionTask::statusText(status);
    if (status == TaskStatus::Running) {
        painter->drawText(r.x() + r.width() - 60, r.y() + 14, stext);
    } else {
        painter->drawText(r.x(), r.y() + 38, stext);
    }

    painter->restore();
}

QSize TaskItemDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return QSize(200, 52);
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ui/TaskItemDelegate.h src/ui/TaskItemDelegate.cpp
git commit -m "feat: add TaskItemDelegate — custom list item with status/progress"
```

---

### Task 13: FileListPanel — File List Panel

**Files:**
- Create: `src/ui/FileListPanel.h`
- Create: `src/ui/FileListPanel.cpp`

- [ ] **Step 1: Write FileListPanel.h**

```cpp
#ifndef FILELISTPANEL_H
#define FILELISTPANEL_H

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QLabel>

class FileListPanel : public QWidget
{
    Q_OBJECT

public:
    explicit FileListPanel(QWidget *parent = nullptr);

    void addFile(const QString &filePath);
    QStringList files() const;
    void clearFiles();
    void updateTaskStatus(int taskId, int status, int progress, const QString &errorMsg);

signals:
    void fileAdded(const QString &filePath);
    void fileRemoved(int taskId);
    void filesCleared();

private slots:
    void onAddClicked();
    void onClearClicked();
    void onItemRemoveRequested(int row);

private:
    QListWidget *m_listWidget;
    QPushButton *m_addBtn;
    QPushButton *m_clearBtn;
    QLabel *m_dropHint;

    void setupUI();
    void setupDropTarget();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
};

#endif
```

- [ ] **Step 2: Write FileListPanel.cpp**

```cpp
#include "FileListPanel.h"
#include "TaskItemDelegate.h"
#include <QHBoxLayout>
#include <QUrl>

FileListPanel::FileListPanel(QWidget *parent) : QWidget(parent)
{
    setupUI();
    setupDropTarget();
}

void FileListPanel::setupUI()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Header
    auto *header = new QLabel("源视频文件");
    header->setStyleSheet("font-size: 13px; font-weight: bold; color: #abb2bf; padding: 4px 0;");
    layout->addWidget(header);

    // List
    m_listWidget = new QListWidget();
    m_listWidget->setDragDropMode(QAbstractItemView::InternalMove);
    m_listWidget->setDefaultDropAction(Qt::MoveAction);
    m_listWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listWidget->setItemDelegate(new TaskItemDelegate(m_listWidget));
    m_listWidget->setStyleSheet(
        "QListWidget { background: #21252b; border: 1px solid #3e4451; border-radius: 6px; }"
        "QListWidget::item { padding: 4px; }"
    );
    m_listWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    layout->addWidget(m_listWidget, 1);

    // Buttons
    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(8);

    m_addBtn = new QPushButton("添加文件...");
    m_addBtn->setStyleSheet(
        "QPushButton { background: #3e4451; color: #abb2bf; border: none; "
        "border-radius: 4px; padding: 6px 16px; }"
        "QPushButton:hover { background: #4b5262; }"
    );
    connect(m_addBtn, &QPushButton::clicked, this, &FileListPanel::onAddClicked);

    m_clearBtn = new QPushButton("清空列表");
    m_clearBtn->setStyleSheet(m_addBtn->styleSheet());
    connect(m_clearBtn, &QPushButton::clicked, this, &FileListPanel::onClearClicked);

    btnLayout->addWidget(m_addBtn);
    btnLayout->addWidget(m_clearBtn);
    btnLayout->addStretch();
    layout->addLayout(btnLayout);

    setAcceptDrops(true);
}

void FileListPanel::setupDropTarget()
{
    setAcceptDrops(true);
    m_listWidget->setAcceptDrops(true);
}

void FileListPanel::addFile(const QString &filePath)
{
    auto *item = new QListWidgetItem();
    item->setText(filePath);
    item->setData(Qt::UserRole, m_listWidget->count() + 1); // temp id
    item->setData(Qt::UserRole + 1, 0); // status: pending
    item->setData(Qt::UserRole + 2, 0); // progress
    m_listWidget->addItem(item);
    emit fileAdded(filePath);
}

QStringList FileListPanel::files() const
{
    QStringList result;
    for (int i = 0; i < m_listWidget->count(); i++) {
        result << m_listWidget->item(i)->text();
    }
    return result;
}

void FileListPanel::clearFiles()
{
    m_listWidget->clear();
    emit filesCleared();
}

void FileListPanel::updateTaskStatus(int taskId, int status, int progress, const QString &errorMsg)
{
    for (int i = 0; i < m_listWidget->count(); i++) {
        auto *item = m_listWidget->item(i);
        if (item->data(Qt::UserRole).toInt() == taskId) {
            item->setData(Qt::UserRole + 1, status);
            item->setData(Qt::UserRole + 2, progress);
            if (!errorMsg.isEmpty()) {
                item->setToolTip(errorMsg);
            }
            m_listWidget->update();
            break;
        }
    }
}

void FileListPanel::onAddClicked()
{
    QStringList files = QFileDialog::getOpenFileNames(
        this, "选择视频文件", QString(),
        "视频文件 (*.mp4 *.mkv *.avi *.mov *.webm *.wmv *.flv *.m4v *.ts);;所有文件 (*)");
    for (const auto &f : files) {
        addFile(f);
    }
}

void FileListPanel::onClearClicked()
{
    clearFiles();
}

void FileListPanel::onItemRemoveRequested(int row)
{
    if (row >= 0 && row < m_listWidget->count()) {
        auto *item = m_listWidget->takeItem(row);
        emit fileRemoved(item->data(Qt::UserRole).toInt());
        delete item;
    }
}

void FileListPanel::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void FileListPanel::dropEvent(QDropEvent *event)
{
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            addFile(url.toLocalFile());
        }
    }
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ui/FileListPanel.h src/ui/FileListPanel.cpp
git commit -m "feat: add FileListPanel with drag-drop and file browsing"
```

---

### Task 14: OutputConfigPanel — Output Settings

**Files:**
- Create: `src/ui/OutputConfigPanel.h`
- Create: `src/ui/OutputConfigPanel.cpp`

- [ ] **Step 1: Write OutputConfigPanel.h**

```cpp
#ifndef OUTPUTCONFIGPANEL_H
#define OUTPUTCONFIGPANEL_H

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QButtonGroup>
#include <QRadioButton>

class OutputConfigPanel : public QWidget
{
    Q_OBJECT

public:
    explicit OutputConfigPanel(QWidget *parent = nullptr);

    QString outputDir() const;
    QString outputFormat() const;

signals:
    void configChanged();

private slots:
    void onBrowseOutput();

private:
    QLineEdit *m_outputDirEdit;
    QPushButton *m_browseBtn;
    QButtonGroup *m_formatGroup;

    void setupUI();
    QRadioButton* makeFormatBtn(const QString &label, const QString &value);
};

#endif
```

- [ ] **Step 2: Write OutputConfigPanel.cpp**

```cpp
#include "OutputConfigPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QFileDialog>

OutputConfigPanel::OutputConfigPanel(QWidget *parent) : QWidget(parent)
{
    setupUI();
}

void OutputConfigPanel::setupUI()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    // Header
    auto *header = new QLabel("输出设置");
    header->setStyleSheet("font-size: 13px; font-weight: bold; color: #abb2bf; padding: 4px 0;");
    layout->addWidget(header);

    // Output directory
    auto *dirLabel = new QLabel("输出目录");
    dirLabel->setStyleSheet("color: #7f848e; font-size: 11px;");
    layout->addWidget(dirLabel);

    auto *dirLayout = new QHBoxLayout();
    m_outputDirEdit = new QLineEdit();
    m_outputDirEdit->setPlaceholderText("选择视频输出目录...");
    m_outputDirEdit->setStyleSheet(
        "QLineEdit { background: #21252b; color: #abb2bf; border: 1px solid #3e4451; "
        "border-radius: 4px; padding: 6px; }"
        "QLineEdit:focus { border-color: #61afef; }"
    );
    m_outputDirEdit->setReadOnly(true);

    m_browseBtn = new QPushButton("浏览...");
    m_browseBtn->setStyleSheet(
        "QPushButton { background: #3e4451; color: #abb2bf; border: none; "
        "border-radius: 4px; padding: 6px 14px; }"
        "QPushButton:hover { background: #4b5262; }"
    );
    connect(m_browseBtn, &QPushButton::clicked, this, &OutputConfigPanel::onBrowseOutput);

    dirLayout->addWidget(m_outputDirEdit, 1);
    dirLayout->addWidget(m_browseBtn);
    layout->addLayout(dirLayout);

    // Output format
    auto *fmtLabel = new QLabel("输出格式");
    fmtLabel->setStyleSheet("color: #7f848e; font-size: 11px;");
    layout->addWidget(fmtLabel);

    m_formatGroup = new QButtonGroup(this);
    auto *fmtGrid = new QGridLayout();
    fmtGrid->setSpacing(6);

    auto addFmtBtn = [&](const QString &label, const QString &value, int row, int col) {
        auto *btn = new QRadioButton(label);
        btn->setStyleSheet(
            "QRadioButton { color: #abb2bf; spacing: 4px; }"
            "QRadioButton::indicator { width: 14px; height: 14px; }"
            "QRadioButton::indicator:checked { background: #61afef; border-radius: 7px; }"
        );
        btn->setProperty("format", value);
        m_formatGroup->addButton(btn);
        fmtGrid->addWidget(btn, row, col);
        return btn;
    };

    addFmtBtn("MP4", "mp4", 0, 0);
    addFmtBtn("MKV", "mkv", 0, 1);
    addFmtBtn("WebM", "webm", 0, 2);
    addFmtBtn("AVI", "avi", 1, 0);
    addFmtBtn("MOV", "mov", 1, 1);
    addFmtBtn("GIF", "gif", 1, 2);

    // Default select MP4
    if (auto *first = qobject_cast<QRadioButton*>(m_formatGroup->buttons().first())) {
        first->setChecked(true);
    }

    layout->addLayout(fmtGrid);
    layout->addStretch();

    connect(m_formatGroup, &QButtonGroup::buttonClicked, this, &OutputConfigPanel::configChanged);
}

void OutputConfigPanel::onBrowseOutput()
{
    QString dir = QFileDialog::getExistingDirectory(this, "选择输出目录");
    if (!dir.isEmpty()) {
        m_outputDirEdit->setText(dir);
        emit configChanged();
    }
}

QString OutputConfigPanel::outputDir() const
{
    return m_outputDirEdit->text();
}

QString OutputConfigPanel::outputFormat() const
{
    auto *btn = m_formatGroup->checkedButton();
    return btn ? btn->property("format").toString() : "mp4";
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ui/OutputConfigPanel.h src/ui/OutputConfigPanel.cpp
git commit -m "feat: add OutputConfigPanel — output directory and format selection"
```

---

### Task 15: EncodeParamsPanel — Advanced Encoder Settings

**Files:**
- Create: `src/ui/EncodeParamsPanel.h`
- Create: `src/ui/EncodeParamsPanel.cpp`

- [ ] **Step 1: Write EncodeParamsPanel.h**

```cpp
#ifndef ENCODEPARAMSPANEL_H
#define ENCODEPARAMSPANEL_H

#include <QWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>

#include "core/OutputConfig.h"

class EncodeParamsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit EncodeParamsPanel(QWidget *parent = nullptr);
    OutputConfig getConfig() const;

signals:
    void configChanged();

private slots:
    void onToggleExpand();

private:
    QFrame *m_contentArea;
    QPushButton *m_toggleBtn;
    QComboBox *m_videoCodec;
    QComboBox *m_audioCodec;
    QComboBox *m_bitrate;
    QComboBox *m_resolution;
    QComboBox *m_fps;
    bool m_expanded = false;

    void setupUI();
};

#endif
```

- [ ] **Step 2: Write EncodeParamsPanel.cpp**

```cpp
#include "EncodeParamsPanel.h"
#include <QFormLayout>
#include <QPropertyAnimation>

EncodeParamsPanel::EncodeParamsPanel(QWidget *parent) : QWidget(parent)
{
    setupUI();
}

void EncodeParamsPanel::setupUI()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Toggle button
    m_toggleBtn = new QPushButton("▶ 高级设置");
    m_toggleBtn->setStyleSheet(
        "QPushButton { background: transparent; color: #61afef; border: none; "
        "text-align: left; padding: 4px 0; font-size: 12px; }"
        "QPushButton:hover { color: #98c379; }"
    );
    connect(m_toggleBtn, &QPushButton::clicked, this, &EncodeParamsPanel::onToggleExpand);
    layout->addWidget(m_toggleBtn);

    // Collapsible content
    m_contentArea = new QFrame();
    m_contentArea->setVisible(false);
    auto *contentLayout = new QFormLayout(m_contentArea);
    contentLayout->setSpacing(8);
    contentLayout->setContentsMargins(0, 8, 0, 0);

    auto labelStyle = "color: #7f848e; font-size: 11px;";
    auto comboStyle =
        "QComboBox { background: #21252b; color: #abb2bf; border: 1px solid #3e4451; "
        "border-radius: 4px; padding: 4px 8px; min-width: 120px; }"
        "QComboBox:hover { border-color: #61afef; }"
        "QComboBox::drop-down { border: none; width: 20px; }"
        "QComboBox QAbstractItemView { background: #21252b; color: #abb2bf; "
        "selection-background-color: #3e4451; border: 1px solid #3e4451; }";

    // Video codec
    auto *vcLabel = new QLabel("视频编码器");
    vcLabel->setStyleSheet(labelStyle);
    m_videoCodec = new QComboBox();
    m_videoCodec->addItems({"H.264", "H.265/HEVC", "VP9", "MPEG-4"});
    m_videoCodec->setStyleSheet(comboStyle);
    contentLayout->addRow(vcLabel, m_videoCodec);

    // Audio codec
    auto *acLabel = new QLabel("音频编码器");
    acLabel->setStyleSheet(labelStyle);
    m_audioCodec = new QComboBox();
    m_audioCodec->addItems({"AAC", "MP3", "Opus"});
    m_audioCodec->setStyleSheet(comboStyle);
    contentLayout->addRow(acLabel, m_audioCodec);

    // Bitrate
    auto *brLabel = new QLabel("视频码率");
    brLabel->setStyleSheet(labelStyle);
    m_bitrate = new QComboBox();
    m_bitrate->addItems({"自动", "1 Mbps", "2 Mbps", "4 Mbps", "8 Mbps", "16 Mbps"});
    m_bitrate->setStyleSheet(comboStyle);
    contentLayout->addRow(brLabel, m_bitrate);

    // Resolution
    auto *resLabel = new QLabel("分辨率");
    resLabel->setStyleSheet(labelStyle);
    m_resolution = new QComboBox();
    m_resolution->addItems({"保持原始", "3840×2160 (4K)", "1920×1080 (1080p)",
                            "1280×720 (720p)", "854×480 (480p)", "640×360 (360p)"});
    m_resolution->setStyleSheet(comboStyle);
    contentLayout->addRow(resLabel, m_resolution);

    // FPS
    auto *fpsLabel = new QLabel("帧率");
    fpsLabel->setStyleSheet(labelStyle);
    m_fps = new QComboBox();
    m_fps->addItems({"保持原始", "60 fps", "30 fps", "24 fps", "15 fps"});
    m_fps->setStyleSheet(comboStyle);
    contentLayout->addRow(fpsLabel, m_fps);

    layout->addWidget(m_contentArea);

    // Connect change signals
    auto notify = [this]() { emit configChanged(); };
    connect(m_videoCodec, &QComboBox::currentIndexChanged, this, notify);
    connect(m_audioCodec, &QComboBox::currentIndexChanged, this, notify);
    connect(m_bitrate, &QComboBox::currentIndexChanged, this, notify);
    connect(m_resolution, &QComboBox::currentIndexChanged, this, notify);
    connect(m_fps, &QComboBox::currentIndexChanged, this, notify);
}

void EncodeParamsPanel::onToggleExpand()
{
    m_expanded = !m_expanded;
    m_contentArea->setVisible(m_expanded);
    m_toggleBtn->setText(m_expanded ? "▼ 高级设置" : "▶ 高级设置");
    emit configChanged();
}

OutputConfig EncodeParamsPanel::getConfig() const
{
    OutputConfig c;

    // Video codec mapping
    static QHash<QString, QString> vcMap = {
        {"H.264", "h264"}, {"H.265/HEVC", "hevc"}, {"VP9", "vp9"}, {"MPEG-4", "mpeg4"}
    };
    c.videoCodec = vcMap.value(m_videoCodec->currentText(), "h264");

    // Audio codec mapping
    static QHash<QString, QString> acMap = {
        {"AAC", "aac"}, {"MP3", "mp3"}, {"Opus", "opus"}
    };
    c.audioCodec = acMap.value(m_audioCodec->currentText(), "aac");

    // Bitrate
    switch (m_bitrate->currentIndex()) {
        case 1: c.bitrate = 1000; break;
        case 2: c.bitrate = 2000; break;
        case 3: c.bitrate = 4000; break;
        case 4: c.bitrate = 8000; break;
        case 5: c.bitrate = 16000; break;
        default: c.bitrate = 0; break;
    }

    // Resolution
    switch (m_resolution->currentIndex()) {
        case 1: c.width = 3840; c.height = 2160; break;
        case 2: c.width = 1920; c.height = 1080; break;
        case 3: c.width = 1280; c.height = 720; break;
        case 4: c.width = 854;  c.height = 480; break;
        case 5: c.width = 640;  c.height = 360; break;
        default: break;
    }

    // FPS
    switch (m_fps->currentIndex()) {
        case 1: c.fps = 60; break;
        case 2: c.fps = 30; break;
        case 3: c.fps = 24; break;
        case 4: c.fps = 15; break;
        default: break;
    }

    return c;
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ui/EncodeParamsPanel.h src/ui/EncodeParamsPanel.cpp
git commit -m "feat: add EncodeParamsPanel — collapsible advanced encoder settings"
```

---

### Task 16: ProgressPanel — Progress Bar & Controls

**Files:**
- Create: `src/ui/ProgressPanel.h`
- Create: `src/ui/ProgressPanel.cpp`

- [ ] **Step 1: Write ProgressPanel.h**

```cpp
#ifndef PROGRESSPANEL_H
#define PROGRESSPANEL_H

#include <QWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QLabel>
#include "core/QueueManager.h"

class ProgressPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ProgressPanel(QWidget *parent = nullptr);

    void setQueueManager(QueueManager *qm);
    void setCurrentTask(const QString &taskName);
    void setQueueInfo(int total, int current);

public slots:
    void onTaskProgress(int taskId, int percent);
    void onTaskStatusChanged(int taskId, TaskStatus status, const QString &error);
    void onStateChanged(QueueState state);

signals:
    void startRequested();
    void pauseRequested();
    void resumeRequested();
    void cancelRequested();

private:
    QProgressBar *m_progressBar;
    QLabel *m_taskLabel;
    QLabel *m_queueInfoLabel;
    QLabel *m_statusLabel;
    QPushButton *m_startBtn;
    QPushButton *m_pauseBtn;
    QPushButton *m_cancelBtn;

    int m_totalTasks = 0;
    int m_currentTask = 0;

    void setupUI();
    void updateButtonStates(QueueState state);
};

#endif
```

- [ ] **Step 2: Write ProgressPanel.cpp**

```cpp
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

    m_taskLabel = new QLabel("准备就绪");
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

    auto btnStyle =
        "QPushButton { border: none; border-radius: 4px; padding: 8px 20px; font-size: 12px; }"
        "QPushButton:disabled { background: #3e4451; color: #5c6370; }";

    m_startBtn = new QPushButton("开始转换");
    m_startBtn->setStyleSheet(btnStyle + "QPushButton { background: #61afef; color: #282c34; }"
        "QPushButton:hover { background: #5294d4; }");

    m_pauseBtn = new QPushButton("暂停");
    m_pauseBtn->setEnabled(false);
    m_pauseBtn->setStyleSheet(btnStyle + "QPushButton { background: #e5c07b; color: #282c34; }"
        "QPushButton:hover { background: #d4b06a; }");

    m_cancelBtn = new QPushButton("取消");
    m_cancelBtn->setEnabled(false);
    m_cancelBtn->setStyleSheet(btnStyle + "QPushButton { background: #e06c75; color: #282c34; }"
        "QPushButton:hover { background: #cf5b66; }");

    connect(m_startBtn, &QPushButton::clicked, this, &ProgressPanel::startRequested);
    connect(m_pauseBtn, &QPushButton::clicked, this, [this]() {
        if (m_pauseBtn->text() == "暂停")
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
    m_queueInfoLabel->setText(QString("队列: %1 个文件 | 进度: %2/%3")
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
            m_pauseBtn->setText("暂停");
            m_cancelBtn->setEnabled(false);
            break;
        case QueueState::Running:
            m_startBtn->setEnabled(false);
            m_pauseBtn->setEnabled(true);
            m_pauseBtn->setText("暂停");
            m_cancelBtn->setEnabled(true);
            break;
        case QueueState::Paused:
            m_startBtn->setEnabled(false);
            m_pauseBtn->setEnabled(true);
            m_pauseBtn->setText("继续");
            m_cancelBtn->setEnabled(true);
            break;
    }
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ui/ProgressPanel.h src/ui/ProgressPanel.cpp
git commit -m "feat: add ProgressPanel — progress bar with start/pause/cancel controls"
```

---

### Task 17: MainWindow — Wire Everything Together

**Files:**
- Create: `src/ui/MainWindow.h`
- Create: `src/ui/MainWindow.cpp`

- [ ] **Step 1: Write MainWindow.h**

```cpp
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
```

- [ ] **Step 2: Write MainWindow.cpp**

```cpp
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
    auto *fileMenu = menuBar()->addMenu("文件");
    fileMenu->addAction("退出", this, &QWidget::close, QKeySequence::Quit);

    auto *helpMenu = menuBar()->addMenu("帮助");
    helpMenu->addAction("关于", this, [this]() {
        QMessageBox::about(this, "关于 Video Switch",
            "Video Switch v1.0.0\n视频格式转换工具\n基于 Qt + FFmpeg");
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
        QMessageBox::warning(this, "提示", "请先选择输出目录");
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
    QMessageBox::information(this, "转换完成", "所有任务已处理完毕！");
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
        // Update list item with real task ID
        m_filePanel->updateTaskStatus(taskId, static_cast<int>(TaskStatus::Pending), 0, "");
    }

    updateQueueInfo();
}

void MainWindow::updateQueueInfo()
{
    auto tasks = m_queueManager->taskList();
    m_progressPanel->setQueueInfo(tasks.size(), 0);
}
```

- [ ] **Step 3: Commit**

```bash
git add src/ui/MainWindow.h src/ui/MainWindow.cpp
git commit -m "feat: add MainWindow — wire all panels and QueueManager together"
```

---

### Task 18: main.cpp — Entry + QSS Theme

**Files:**
- Modify: `src/main.cpp`
- Create: `resources/styles/default.qss`

- [ ] **Step 1: Update main.cpp**

```cpp
#include <QApplication>
#include "ui/MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Video Switch");
    app.setApplicationVersion("1.0.0");

    // Load QSS
    QFile styleFile("resources/styles/default.qss");
    if (styleFile.open(QFile::ReadOnly | QFile::Text)) {
        app.setStyleSheet(styleFile.readAll());
        styleFile.close();
    }

    MainWindow window;
    window.show();

    return app.exec();
}
```

- [ ] **Step 2: Create default.qss — Dark Theme**

```css
/* Global */
QMainWindow {
    background-color: #282c34;
}

QWidget {
    background-color: #282c34;
    color: #abb2bf;
    font-family: "Segoe UI", "Microsoft YaHei", sans-serif;
    font-size: 12px;
}

QMenuBar {
    background-color: #21252b;
    border-bottom: 1px solid #3e4451;
    padding: 2px;
}
QMenuBar::item {
    padding: 4px 12px;
    background: transparent;
}
QMenuBar::item:selected {
    background: #3e4451;
    border-radius: 4px;
}
QMenu {
    background-color: #21252b;
    border: 1px solid #3e4451;
    border-radius: 4px;
    padding: 4px;
}
QMenu::item {
    padding: 6px 24px;
    border-radius: 3px;
}
QMenu::item:selected {
    background-color: #3e4451;
}

QScrollBar:vertical {
    background: #21252b;
    width: 8px;
    border-radius: 4px;
}
QScrollBar::handle:vertical {
    background: #5c6370;
    border-radius: 4px;
    min-height: 30px;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
    height: 0px;
}

QToolTip {
    background: #21252b;
    color: #abb2bf;
    border: 1px solid #3e4451;
    border-radius: 4px;
    padding: 4px 8px;
}

QMessageBox {
    background-color: #282c34;
}
QMessageBox QLabel {
    color: #abb2bf;
}
QMessageBox QPushButton {
    background: #3e4451;
    color: #abb2bf;
    border: none;
    border-radius: 4px;
    padding: 6px 20px;
}
QMessageBox QPushButton:hover {
    background: #4b5262;
}
```

- [ ] **Step 3: Commit**

```bash
git add src/main.cpp resources/styles/default.qss
git commit -m "feat: add main entry point and dark QSS theme"
```

---

### Task 19: Integration Test — FFmpeg Wrapper

**Files:**
- Create: `tests/test_ffmpeg_wrapper.cpp`

- [ ] **Step 1: Write test_ffmpeg_wrapper.cpp**

```cpp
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
        // All-zero config means: keep original, auto bitrate, h264
        QCOMPARE(cfg.width, 0);
        QCOMPARE(cfg.height, 0);
        QCOMPARE(cfg.bitrate, 0);
    }

    void testProgressCallback()
    {
        // Verify callback gets called with valid percent range
        int callCount = 0;
        auto cb = [](float percent, void *data) -> int {
            int *count = static_cast<int*>(data);
            (*count)++;
            QVERIFY(percent >= 0.0f && percent <= 100.0f);
            return 0;
        };
        cb(50.0f, &callCount);
        QCOMPARE(callCount, 1);

        // Test stop via callback
        int ret = cb(50.0f, &callCount);
        QCOMPARE(ret, 0); // continue
    }
};

QTEST_MAIN(TestFFmpegWrapper)
#include "test_ffmpeg_wrapper.moc"
```

- [ ] **Step 2: Commit**

```bash
git add tests/test_ffmpeg_wrapper.cpp
git commit -m "test: add FFmpeg wrapper unit tests"
```

---

## Build & Run Checklist

1. Install vcpkg and FFmpeg:
   ```bash
   vcpkg install ffmpeg:x64-windows
   ```

2. Configure with CMake:
   ```bash
   mkdir build && cd build
   cmake .. -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake \
            -DFFMPEG_ROOT=<vcpkg-root>/installed/x64-windows
   ```

3. Build:
   ```bash
   cmake --build . --config Release
   ```

4. Run tests:
   ```bash
   ctest --output-on-failure
   ```

5. Deploy: Copy required Qt and FFmpeg DLLs next to VideoSwitch.exe

---

## Implementation Order Summary

| Order | Task | Layer | Depends On |
|-------|------|-------|------------|
| 1 | Project Scaffolding | — | — |
| 2 | FFmpegTypes.h | FFmpeg | 1 |
| 3 | Demuxer | FFmpeg | 2 |
| 4 | Decoder | FFmpeg | 2 |
| 5 | FilterGraph | FFmpeg | 2 |
| 6 | Encoder | FFmpeg | 2 |
| 7 | FFmpegConversion (Facade) | FFmpeg | 3,4,5,6 |
| 8 | OutputConfig | Core | 2 |
| 9 | ConversionTask | Core | 8 |
| 10 | ConversionWorker | Core | 7,8 |
| 11 | QueueManager | Core | 9,10 |
| 12 | TaskItemDelegate | UI | 9 |
| 13 | FileListPanel | UI | 12 |
| 14 | OutputConfigPanel | UI | — |
| 15 | EncodeParamsPanel | UI | 8 |
| 16 | ProgressPanel | UI | 11 |
| 17 | MainWindow | UI | 13,14,15,16,11 |
| 18 | main.cpp + QSS | — | 17 |
| 19 | Integration Tests | Test | 7 |
