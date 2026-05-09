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
