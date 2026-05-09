#include "FFmpegConversion.h"
#include "Demuxer.h"
#include "Decoder.h"
#include "Encoder.h"
#include "FilterGraph.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/frame.h>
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
        case FF_CONT_MP4: return AV_CODEC_ID_H264;
        case FF_CONT_MKV: return AV_CODEC_ID_H264;
        case FF_CONT_AVI: return AV_CODEC_ID_MPEG4;
        case FF_CONT_MOV: return AV_CODEC_ID_H264;
        case FF_CONT_WEBM: return AV_CODEC_ID_VP9;
        case FF_CONT_GIF:  return AV_CODEC_ID_NONE;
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

    // 2. Open video decoder
    if (ctx->has_video) {
        AVFormatContext *ifmt = demuxer_get_fmt_ctx(ctx->demuxer);
        ctx->v_dec = decoder_open(ifmt->streams[ctx->v_stream_idx]->codecpar, errbuf, errbuf_size);
        if (!ctx->v_dec) { delete ctx; return nullptr; }
        AVCodecContext *vdec_ctx = decoder_get_ctx(ctx->v_dec);
        ctx->src_v_fmt = vdec_ctx->pix_fmt;
    }

    // Audio will be stream-copied (not re-encoded) — no decoder needed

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
