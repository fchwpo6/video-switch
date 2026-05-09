#ifndef DEMUXER_H
#define DEMUXER_H

#include <stdint.h>

struct AVFormatContext;
struct AVPacket;

typedef struct DemuxerInfo {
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
