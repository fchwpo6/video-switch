#ifndef ENCODER_H
#define ENCODER_H

#include "FFmpegTypes.h"
#include <stdint.h>

struct AVFormatContext;
struct AVCodecContext;
struct AVStream;
struct AVFrame;
struct AVPacket;
struct DemuxerInfo;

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
