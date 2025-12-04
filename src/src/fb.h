////////////////////////////////////////////////////////////////////////////////
// Fast Megadrive 4bpp framebuffer emulation
// by GliGli
////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <genesis.h>
#include "transition_helper.h"

//#define FB_DEBUG_LINES_LEFT

#define FB_ABS_ADDR 0xff8000
#define FB_ABS_PTR ((u16 *) FB_ABS_ADDR)

#define FB_TILES_OFFSET 16 // in tiles

extern VDPPlan fb_plan;
extern s16 fb_width;
extern s16 fb_height;
extern u16 fb_size; // in bytes

#define FB_INIT_INTERLACED 1
#define FB_INIT_FULL_FRAME 2
#define FB_INIT_NO_CLEAR_FB 4
#define FB_INIT_KEEP_VDP_ON 8
#define FB_INIT_TM_PRIORITY 16

void FB_MEM_init(void); // call this once at ROM entry to reserve FB memory
void FB_init(VDPPlan plan, u8 palette, s16 width, s16 height, u16 flags);
void FB_close(void);
void FB_clear(void);
void FB_setScroll(s16 x, s16 y);
void FB_upload(s16 width, s16 height, u8 interlaced, u8 halfheight);

// flags: 1=prepare, 2=first half, 4=second_half, 8=reenable VDP, 16=don't wait fb_readyToUpload, 32=handle 68k bus locking, 64=redirect vblank to fb_readyToUpload
void FB_uploadInterlacedEx(s16 width, s16 height, u8 halfheight, u8 flags);

u16 FB_getPlanAddress(void);
