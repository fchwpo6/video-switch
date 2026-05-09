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
