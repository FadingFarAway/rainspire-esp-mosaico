#pragma once
#include <stdint.h>
#include "lighting.h"

namespace actors::detail {

struct Frame {
    uint16_t first;
    int8_t top;
    uint8_t height;
};

// Zoomed rows are clipped before generating a destination pointer. The 1x path
// accounts for most draws, with no scratch buffer or intermediate conversion.
inline void blit(uint16_t* fb, int x, int y, const Frame& frame, bool flip, int scale,
                 const uint32_t* rows, const uint8_t* pixels, const uint16_t* pal) {
    if (!fb || scale < 1 || scale > 480 || x < -480*scale || x > 480*(scale+1) ||
        y < -480*scale || y > 480*(scale+1)) return;
    y += frame.top*scale;
    for (int j=0; j<frame.height && y<480; ++j,y+=scale) {
        if (y+scale<=0) continue;
        const uint32_t row = rows[frame.first+j];
        const int start = int(row>>25)-64;
        const int length = int((row>>18)&127u);
        const uint8_t* src = pixels + 2*(row&0x3ffffu);
        const int left = x + (flip ? 1-start-length : start)*scale;
        const int right = left + length*scale;
        if (right<=0 || left>=480) continue;
        if (scale==1) {
            const int lo = left<0 ? -left : 0;
            const int hi = right>480 ? 480-left : length;
            uint16_t* dst = fb + y*480 + (left+lo);
            for (int i=lo; i<hi; ++i,++dst) {
                const uint8_t c = src[flip ? length-1-i : i];
                if (c) *dst = currentLight.illuminate(pal[c],i,length-1-i);
            }
            continue;
        }
        const int top = y<0 ? 0 : y;
        const int bottom = y+scale>480 ? 480 : y+scale;
        for (int i=0, xx=left; i<length && xx<480; ++i,xx+=scale) {
            const uint8_t c = src[flip ? length-1-i : i];
            if (!c || xx+scale<=0) continue;
            const int lo = xx<0 ? 0 : xx;
            const int hi = xx+scale>480 ? 480 : xx+scale;
            const uint16_t color = currentLight.illuminate(pal[c],i,length-1-i);
            for (int yy=top; yy<bottom; ++yy) {
                uint16_t* dst = fb + yy*480;
                for (int k=lo; k<hi; ++k) dst[k] = color;
            }
        }
    }
}

} // namespace actors::detail
