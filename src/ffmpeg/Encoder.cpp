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

static AVRational make_rational(int num, int den)
{
    AVRational r;
    r.num = num;
    r.den = den;
    return r;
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

    // Video encoder
    if (e->has_video) {
        e->v_enc = make_encoder(v_codec_id, errbuf, errbuf_size);
        if (!e->v_enc) { delete e; return nullptr; }
        e->v_enc->width = cfg->width > 0 ? cfg->width : src_info->width;
        e->v_enc->height = cfg->height > 0 ? cfg->height : src_info->height;
        e->v_enc->time_base = make_rational(1, 90000);
        e->v_enc->framerate = cfg->fps_num > 0
            ? make_rational(cfg->fps_num, cfg->fps_den)
            : make_rational(src_info->fps_num, src_info->fps_den);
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
