#include "control_bmp.h"
#include <string.h>

#define XBOX_control_BMP_HDR 54u
#define XBOX_control_BMP_MAX_W 640u
#define XBOX_control_BMP_MAX_H 512u

static void xbox_control_put16(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
}
static void xbox_control_put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8);
    p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static int xbox_control_write(Xbox_control_WriteChunk writer, void *ctx,
                        const void *bytes, size_t n, Xbox_control_BmpStats *s) {
    if (writer(ctx, bytes, n) != n) {
        s->reason=2u;
        return 0;
    }
    s->bytes_written += (uint32_t)n;
    return 1;
}

int xbox_control_bmp_write(Xbox_preview_ReadWord rd, void *readctx,
                     uint32_t dx, uint32_t dy, uint32_t width,
                     uint32_t height, uint32_t rgb24,
                     Xbox_control_WriteChunk writer, void *writectx,
                     Xbox_control_BmpStats *stats) {
    Xbox_control_BmpStats s = {0u, 0u, 0u, 2166136261u, 1u};
    uint8_t header[XBOX_control_BMP_HDR] = {0};
    uint8_t row[XBOX_control_BMP_MAX_W * 3u + 3u];
    uint32_t stride, x, y, pad, n;
    int ok;
    if (!stats) return 0;
    *stats = s;
    /* The Xbox_preview probe has the validated PS1 row-stride / address bounds. */
    if (!rd || !writer || width == 0u || width > XBOX_control_BMP_MAX_W ||
        height == 0u || height > XBOX_control_BMP_MAX_H ||
        xbox_preview_preview_probe(rd,readctx,dx,dy,width,height,rgb24).invalid)
        return 0;
    stride = (width * 3u + 3u) & ~3u;
    pad = stride - width * 3u;
    n = XBOX_control_BMP_HDR + stride * height;
    header[0]='B'; header[1]='M';
    xbox_control_put32(header+2u,n);
    xbox_control_put32(header+10u,XBOX_control_BMP_HDR);
    xbox_control_put32(header+14u,40u); /* BITMAPINFOHEADER */
    xbox_control_put32(header+18u,width);
    xbox_control_put32(header+22u,height); /* positive = bottom-up */
    xbox_control_put16(header+26u,1u);
    xbox_control_put16(header+28u,24u);
    xbox_control_put32(header+34u,stride*height);
    /* Conventional 72 DPI (pixels per metre). */
    xbox_control_put32(header+38u,2835u);
    xbox_control_put32(header+42u,2835u);
    s.reason=0u;
    if (!xbox_control_write(writer,writectx,header,sizeof(header),&s)) goto done;
    for (y=height; y>0u; --y) {
        for (x=0u; x<width; ++x) {
            uint32_t c=xbox_preview_preview_rgb(rd,readctx,dx,dy,
                                           width,height,rgb24,x,y-1u);
            row[x*3u+0u]=(uint8_t)c;
            row[x*3u+1u]=(uint8_t)(c>>8);
            row[x*3u+2u]=(uint8_t)(c>>16);
            s.image_pixels++;
            if (c) ++s.nonblack_pixels;
            s.checksum=(s.checksum^c)*16777619u;
        }
        if (pad) memset(row+width*3u,0,pad);
        if (!xbox_control_write(writer,writectx,row,stride,&s)) goto done;
    }
 done:
    ok = s.reason == 0u;
    *stats=s;
    return ok;
}
