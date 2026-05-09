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
