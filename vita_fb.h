#ifndef VITA_FB_H
#define VITA_FB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int vita_fb_init(void);
void vita_fb_present(const uint32_t *src_pixels, int src_w, int src_h);
void vita_fb_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
