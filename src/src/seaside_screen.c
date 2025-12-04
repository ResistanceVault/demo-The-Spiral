#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "firefx.h"
#include "rotozoomfx.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

#define SEASIDE_BG_HEIGHT 396

const uint8_t firePal[]={
	0,4,0,6,0,8,0,10,0,42,0,44,0,76,0,110,0,174,0,206,2,238,4,238,8,238,10,238,12,238,14,238
};

void seaside_screen(u32 start, u32 end)
{
	s32 time = start;
	u16 hAddrSave = VDP_getHScrollTableAddress();

	maps_addr = 0x0000; // prevent SGDK from loading font
	VDP_setHScrollTableAddress(0xfc00);
	VDP_setBackgroundColor(0);
	
	firefx_init(PLAN_A, PAL3);
	VDP_waitVSync();

	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);
	
	VDP_setPlanSize(64, 64);
	VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
	VDP_setHorizontalScroll(PLAN_B, 0);
	VDP_setVerticalScroll(PLAN_B, SEASIDE_BG_HEIGHT - SCREEN_HEIGHT);
	VDP_setVerticalScroll(PLAN_A, SCREEN_HEIGHT);
	
	vramIndex = TILE_USERINDEX + (RZ_WIDTH * RZ_HEIGHT) / 64 - seaside_btm.tileset->numTile;
	
	VDP_drawImageEx(PLAN_B, &seaside_btm, TILE_ATTR_FULL(PAL2, 0, 0, 0, vramIndex), 0, seaside_top.map->h, FALSE, DMA);
	vramIndex += seaside_btm.tileset->numTile;

	VDP_drawImageEx(PLAN_B, &seaside_top, TILE_ATTR_FULL(PAL0, 0, 0, 0, vramIndex), 0, 0, FALSE, DMA);
	
	u16* tdata = seaside_top.map->tilemap;
	for(s16 j = 0; j < seaside_top.map->h; ++j)
		for(s16 i = 0; i < seaside_top.map->w; ++i)
			VDP_setTileMapXY(PLAN_B, ((*tdata++) + vramIndex) | TILE_ATTR_HFLIP_MASK, (seaside_top.map->w << 1) - i - 1, j);
	
	VDP_fillTileMap(VDP_PLAN_A, TILE_ATTR_FULL(PAL1, 1, 0, 0, 15), 64 * FIRE_HEIGHT / 8, 64 * SCREEN_HEIGHT / 8);

	vramIndex += seaside_top.tileset->numTile;

	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);

	#define FIRE_IN_LEN (2 * KICK_LEN)
	#define FIRE_OUT_LEN (2 * KICK_LEN)

	const s16 lut_len = 600;
	s16 * scroll_lut = RSE_alloc(lut_len << 1);
	s16 * scroll_pos = scroll_lut;
	u32 simBlkIdx = 0;
	while (simBlkIdx < EASING_TABLE_LEN * FIRE_IN_LEN)
	{
		*scroll_pos++ = FIRE_HEIGHT - (((u32) easing_table[simBlkIdx / FIRE_IN_LEN] * SCREEN_HEIGHT) >> 10);
		simBlkIdx += EASING_TABLE_LEN * 3 * FRAME_LEN;
	}
	simBlkIdx = 0;
	while (simBlkIdx < EASING_TABLE_LEN * FIRE_OUT_LEN)
	{
		*scroll_pos++ = FIRE_HEIGHT - SCREEN_HEIGHT - (((u32) easing_table[simBlkIdx / (FIRE_OUT_LEN * 2)] * SCREEN_HEIGHT / 2) >> 10);
		simBlkIdx += EASING_TABLE_LEN * 3 * FRAME_LEN;
	}
	
	if (scroll_pos >= scroll_lut + lut_len)
		SYS_die("scroll_lut overflow!");
		
	scroll_pos = scroll_lut;
	
	VDP_waitVSync();
	VDP_setPaletteColors(0, seaside_top.palette->data, 32);
	VDP_setPalette(PAL2, seaside_btm.palette->data);
	VDP_setPalette(PAL3, (u16 *)firePal);
	
	time += FIRE_IN_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		VDP_setVerticalScroll(PLAN_A, *scroll_pos++);
		firefx_loop();
	}

	time += FIRE_IN_LEN * 2;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		firefx_loop();
	}

	time += FIRE_OUT_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		VDP_setVerticalScroll(PLAN_A, *scroll_pos++);
		firefx_loop();
	}

	VDP_waitVSync();
	VDP_setPalette(PAL3, palette_black);

	VDP_clearPlan(PLAN_A, TRUE);
	FB_close();

	rzfx_init(PLAN_A, PAL3, bmp_cloud.image);

	VDP_setVerticalScroll(PLAN_A, SCREEN_HEIGHT);
	VDP_setHorizontalScroll(PLAN_A, -SCREEN_WIDTH); // beginning pause

	#define ROTO_LEN (8 * KICK_LEN)
#ifdef FIFTY		
	s16 roto_len = 374;
#else
	s16 roto_len = 448;
#endif
	fix16 rr, r = FIX16(1.6), z = FIX16(5.5);
	u32 * coords = RSE_alloc(roto_len * sizeof(u32));
	s32 inv_roto_len = 65536 / roto_len;
	for(s16 i = 0; i < roto_len; ++i)
	{
		fix16 inc = easing_table[(((roto_len - 1 - i) << 9) * inv_roto_len) >> 16] >> 5;
		r = fix16Add(r, inc);
#ifdef FIFTY		
		z = fix16Sub(z, FIX16(0.12));
		rr = fix16Mul(r, FIX16(1.2));
#else
		z = fix16Sub(z, FIX16(0.1));
		rr = r;
#endif
		coords[i] = rzfx_computeCoordinates(rr, z);
	}

	#define SCROLL_LEN (2 * KICK_LEN)
	while (RSC_GetCurrentBlockIndex() < time + SCROLL_LEN)
	{
		VDP_waitVSync();
		VDP_setVerticalScroll(PLAN_B, SEASIDE_BG_HEIGHT - SCREEN_HEIGHT - (((u32) easing_table[(RSC_GetCurrentBlockIndex() - time) * EASING_TABLE_LEN / SCROLL_LEN] * (SEASIDE_BG_HEIGHT - SCREEN_HEIGHT - 1)) >> 10));
	}

	VDP_fillTileData(0, FB_TILES_OFFSET, RZ_WIDTH * RZ_HEIGHT / (TILE_SIZE * 2), TRUE); // clear framebuffer in VRAM

	time += SCROLL_LEN;
	
	VDP_setPalette(PAL3, bmp_cloud.palette->data);
	VDP_waitVSync();
	VDP_setHorizontalScroll(PLAN_A, (SCREEN_WIDTH - RZ_WIDTH) / 2);
	VDP_setVerticalScroll(PLAN_A, -(SCREEN_HEIGHT - RZ_HEIGHT) / 2);

	RSE_setVIntCallback(rzfx_vInt);
	while (RSC_GetCurrentBlockIndex() < time + ROTO_LEN) {
		rzfx_loop(RZ_TEX_SIZE / 4, RZ_TEX_SIZE / 2, *coords++);
	}
	time += ROTO_LEN;
	
	while (RSC_GetCurrentBlockIndex() < end)
	{
		VDP_waitVSync();
	}
		
	FB_close();
	
	VDP_setHScrollTableAddress(hAddrSave);
}
