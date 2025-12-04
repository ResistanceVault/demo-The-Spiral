#pragma once

#include <genesis.h>

#define RZ_TEX_SIZE 256
#define RZ_WIDTH 248
#define RZ_HEIGHT 192

void rzfx_init(VDPPlan plan, u8 palette, const u8 *tex);
void rzfx_loop(s16 cx, s16 cy, u32 coords);
void rzfx_vInt(void);
u32 rzfx_computeCoordinates(fix16 angle, fix16 zoom);
