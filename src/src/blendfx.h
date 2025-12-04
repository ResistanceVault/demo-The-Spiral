#pragma once

#include <genesis.h>

#define BLENDFX_FB_WIDTH 320
#define BLENDFX_FB_HEIGHT 176

void blendfx_init(VDPPlan plan, u8 palette, u16 height, const u8 * anim, u16 flags);
void blendfx_firstHalf(_voidCallback *cb, u16 up_height, s8 advance);
void blendfx_secondHalf(_voidCallback *cb, u16 up_height, s8 advance);

