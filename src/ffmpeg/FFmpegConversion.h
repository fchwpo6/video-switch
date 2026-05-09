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
