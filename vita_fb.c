#include "vita_fb.h"
#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/dmac.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <string.h>

#define SCREEN_W 960
#define SCREEN_H 544
#define FB_STRIDE 960
#define FB_SIZE   (FB_STRIDE * SCREEN_H * 4)

static SceUID fb_uid[2] = { -1, -1 };
static uint32_t *fb_base[2] = { NULL, NULL };
static int back_idx = 0;
static int power_cb_id = -1;

static uint16_t x_lut_640[SCREEN_W];
static uint16_t y_lut_363[SCREEN_H];
static int lut_ready = 0;

static void init_scale_lut(void) {
    if (lut_ready) return;
    for (int x = 0; x < SCREEN_W; x++) {
        x_lut_640[x] = (uint16_t)((x * 640) / SCREEN_W);
    }
    for (int y = 0; y < SCREEN_H; y++) {
        y_lut_363[y] = (uint16_t)((y * 363) / SCREEN_H);
    }
    lut_ready = 1;
}

static void apply_max_clocks(void) {
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
}

static int power_callback(int notifyId, int notifyCount, int powerInfo, void *common) {
    (void)notifyId;
    (void)notifyCount;
    (void)common;
    if (powerInfo & (SCE_POWER_CB_APP_RESUME | SCE_POWER_CB_SYSTEM_RESUME)) {
        apply_max_clocks();
    }
    return 0;
}

int vita_fb_init(void) {
    if (fb_base[0] != NULL) return 0;

    init_scale_lut();

    /* Lock CPU to 444 MHz and Bus to 222 MHz for maximum software rendering speed */
    apply_max_clocks();

    if (power_cb_id < 0) {
        power_cb_id = sceKernelCreateCallback("supertux_power_cb", 0, power_callback, NULL);
        if (power_cb_id >= 0) {
            scePowerRegisterCallback(power_cb_id);
        }
    }

    size_t aligned_size = (FB_SIZE + 0x3FFFF) & ~0x3FFFF;
    for (int i = 0; i < 2; i++) {
        fb_uid[i] = sceKernelAllocMemBlock(i == 0 ? "display_fb0" : "display_fb1",
                                           SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,
                                           aligned_size, NULL);
        if (fb_uid[i] < 0) return fb_uid[i];
        sceKernelGetMemBlockBase(fb_uid[i], (void **)&fb_base[i]);
        memset(fb_base[i], 0, FB_SIZE);
    }

    back_idx = 1;
    SceDisplayFrameBuf fb = {
        .size = sizeof(SceDisplayFrameBuf),
        .base = fb_base[0],
        .pitch = FB_STRIDE,
        .pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8,
        .width = SCREEN_W,
        .height = SCREEN_H
    };
    return sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
}

void vita_fb_present(const uint32_t *src_pixels, int src_w, int src_h) {
    if (!fb_base[back_idx] || !src_pixels) return;

    /* Re-apply 444 MHz immediately if resumed from LiveArea or sleep */
    sceKernelCheckCallback();

    uint32_t *dst = fb_base[back_idx];

    if (src_w == 640 && src_h == 363) {
        /* Fast LUT-based 1.5x upscale (640x363 -> 960x544) directly to VRAM */
        for (int y = 0; y < SCREEN_H; y++) {
            const uint32_t *src_row = src_pixels + (y_lut_363[y] * 640);
            uint32_t *dst_row = dst + (y * FB_STRIDE);
            for (int x = 0; x < SCREEN_W; x += 3) {
                int sx = (x * 2) / 3;
                uint32_t p0 = src_row[sx];
                uint32_t p1 = src_row[sx + 1];
                dst_row[x]     = p0;
                dst_row[x + 1] = p0;
                dst_row[x + 2] = p1;
            }
        }
    } else if (src_w == 480 && src_h == 272) {
        /* Fast 64-bit word-doubled 2x integer scale (480x272 -> 960x544) directly to VRAM */
        for (int y = 0; y < 272; y++) {
            const uint32_t *src_row = src_pixels + (y * 480);
            uint64_t *dst_row0 = (uint64_t *)(dst + (y * 2) * FB_STRIDE);
            uint64_t *dst_row1 = (uint64_t *)(dst + (y * 2 + 1) * FB_STRIDE);
            for (int x = 0; x < 480; x++) {
                uint64_t px = src_row[x];
                uint64_t doubled = px | (px << 32);
                dst_row0[x] = doubled;
                dst_row1[x] = doubled;
            }
        }
    } else if (src_w == SCREEN_W && src_h == SCREEN_H) {
        sceDmacMemcpy(dst, src_pixels, FB_SIZE);
    } else {
        int copy_w = (src_w < SCREEN_W) ? src_w : SCREEN_W;
        int copy_h = (src_h < SCREEN_H) ? src_h : SCREEN_H;
        for (int y = 0; y < copy_h; y++) {
            sceDmacMemcpy(dst + (y * FB_STRIDE), src_pixels + (y * src_w), copy_w * 4);
        }
    }

    SceDisplayFrameBuf fb = {
        .size = sizeof(SceDisplayFrameBuf),
        .base = dst,
        .pitch = FB_STRIDE,
        .pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8,
        .width = SCREEN_W,
        .height = SCREEN_H
    };
    sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);

    /* Swap back buffer index for next frame */
    back_idx ^= 1;
}

void vita_fb_shutdown(void) {
    if (power_cb_id >= 0) {
        scePowerUnregisterCallback(power_cb_id);
        sceKernelDeleteCallback(power_cb_id);
        power_cb_id = -1;
    }
    for (int i = 0; i < 2; i++) {
        if (fb_uid[i] >= 0) {
            sceKernelFreeMemBlock(fb_uid[i]);
            fb_uid[i] = -1;
            fb_base[i] = NULL;
        }
    }
}
