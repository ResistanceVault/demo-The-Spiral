#pragma once

#include <genesis.h>

#define TERRAIN_FB_WIDTH 320
#define TERRAIN_FB_HEIGHT 144

#define TERRAIN_WIDTH 76
#define TERRAIN_DEPTH 80

#define TERRAIN_COLOR_LUT_ADDR 0xff8000

void terrainfx_init(VDPPlan plan, u8 palette);
void terrainfx_setColorLUT(const u8 *color_lut, u16 line_a, u16 line_b);
void terrainfx_loop(u16 dxy, const u8 *height_map);