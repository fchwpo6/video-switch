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
