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

static SceUID fb_uid = -1;
static uint32_t *fb_base = NULL;
static int power_cb_id = -1;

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
    if (powerInfo & (SCE_POWER_CB_APP_RESUME | SCE_POWER_CB_APP_RESUMED | SCE_POWER_CB_SYSTEM_WAKE)) {
        apply_max_clocks();
    }
    return 0;
}

int vita_fb_init(void) {
    if (fb_base != NULL) return 0;

    /* Max out PS Vita clocks for CPU software rendering */
    apply_max_clocks();

    if (power_cb_id < 0) {
        power_cb_id = sceKernelCreateCallback("supertux_power_cb", 0, power_callback, NULL);
        if (power_cb_id >= 0) {
            scePowerRegisterCallback(power_cb_id);
        }
    }

    fb_uid = sceKernelAllocMemBlock("display_fb",
                                    SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,
                                    (FB_SIZE + 0x3FFFF) & ~0x3FFFF, NULL);
    if (fb_uid < 0) return fb_uid;
    sceKernelGetMemBlockBase(fb_uid, (void **)&fb_base);
    memset(fb_base, 0, FB_SIZE);
    SceDisplayFrameBuf fb = {
        .size = sizeof(SceDisplayFrameBuf),
        .base = fb_base,
        .pitch = FB_STRIDE,
        .pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8,
        .width = SCREEN_W,
        .height = SCREEN_H
    };
    return sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
}

void vita_fb_present(const uint32_t *src_pixels, int src_w, int src_h) {
    if (!fb_base || !src_pixels) return;

    /* Pump Vita kernel callbacks so power resume events fire immediately */
    sceKernelCheckCallback();

    if (src_w == SCREEN_W && src_h == SCREEN_H) {
        /* Fast single-shot hardware DMA directly to CDRAM */
        sceDmacMemcpy(fb_base, src_pixels, FB_SIZE);
    } else {
        int copy_w = (src_w < SCREEN_W) ? src_w : SCREEN_W;
        int copy_h = (src_h < SCREEN_H) ? src_h : SCREEN_H;
        for (int y = 0; y < copy_h; y++) {
            sceDmacMemcpy(fb_base + (y * FB_STRIDE), src_pixels + (y * src_w), copy_w * 4);
        }
    }
    sceDisplayWaitVblankStart();
}

void vita_fb_shutdown(void) {
    if (power_cb_id >= 0) {
        scePowerUnregisterCallback(power_cb_id);
        sceKernelDeleteCallback(power_cb_id);
        power_cb_id = -1;
    }
    if (fb_uid >= 0) {
        sceKernelFreeMemBlock(fb_uid);
        fb_uid = -1;
        fb_base = NULL;
    }
}
