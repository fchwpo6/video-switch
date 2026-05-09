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
