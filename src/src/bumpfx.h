#pragma once

#include <genesis.h>

#define BFX_LMAP_SIZE 256
#define BFX_BMAP_WIDTH 320
#define BFX_BMAP_HEIGHT 208
#define BFX_HMAP_Y_OFFSET 0

typedef u8 bfx_lptr_t[BFX_LMAP_SIZE];

void bumpfx_init(VDPPlan plan, u8 palette, const s16 *bumpMap, const bfx_lptr_t * lightMap);
void bumpfx_loop(s16 lx, s16 ly);