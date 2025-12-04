#pragma once

#include <genesis.h>

void panofx_init(VDPPlan plan, s16 width, s16 height, u16 flags, u8 palette);
void panofx_loop(const u8 * pano, const u8 * tex, s16 width, s16 height);
void uvmap_loop_s32(s32 offset, const u8 * pano_a, const u8 * pano_b, const u8 * tex, s16 width, s16 height);
void uvmap_loop_s32_half(const u8 * pano, const u8 * tex, s16 width, s16 height, u8 half);
