#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "bumpfx.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

void FB_hInt(void);

static const ALIGNED(4) u8 bluGrnYelPal[32]={
	0,0,2,0,4,0,6,32,8,32,8,64,10,64,10,96,10,160,8,192,8,196,6,192,6,198,6,236,10,238,14,238
};

static const ALIGNED(4) u8 bluCynWitPal[32]={
	0,0,2,0,4,0,6,32,8,32,8,64,10,64,10,96,10,160,10,192,12,192,14,192,14,198,14,232,14,234,14,238
};

static const ALIGNED(4) u8 halfBluCynPal[32]={
	0,0,0,0,0,0,0,0,2,0,4,0,4,32,6,32,6,66,8,96,10,98,10,132,10,134,12,134,12,168,12,202
};

static s16 *pre_lxs = NULL;
static s16 *pre_lys = NULL;
static u16 *pal_trans[4] = {0};

static void precalc_bump(void)
{
	//KDebug_StartTimer();

	pal_trans[0] = RSE_alloc(FRAMES_PER_BEAT_RAW * 4 * sizeof(s16) * 16);
	RSE_initEasedFading(palette_black, (u16*) bluGrnYelPal, 16);
	RSE_buildEasedFadingTable(pal_trans[0], 4, 2, FRAMES_PER_BEAT_RAW * 4);

	pal_trans[1] = RSE_alloc(FRAMES_PER_BEAT_RAW * 2 * sizeof(s16) * 16);
	RSE_initEasedFading((u16*) bluGrnYelPal, (u16*) halfBluCynPal, 16);
	RSE_buildEasedFadingTable(pal_trans[1], 4, 1, FRAMES_PER_BEAT_RAW * 2);

	pal_trans[2] = RSE_alloc(FRAMES_PER_BEAT_RAW * 2 * sizeof(s16) * 16);
	RSE_initEasedFading((u16*) halfBluCynPal, (u16*) bluCynWitPal, 16);
	RSE_buildEasedFadingTable(pal_trans[2], 2, 1, FRAMES_PER_BEAT_RAW * 2);

	pal_trans[3] = RSE_alloc(FRAMES_PER_BEAT_RAW * 2 * sizeof(s16) * 16);
	RSE_initEasedFading((u16*) bluCynWitPal, (u16*) halfBluCynPal, 16);
	RSE_buildEasedFadingTable(pal_trans[3], 4, 1, FRAMES_PER_BEAT_RAW * 2);

	#define LISS_LUT_LEN 1536
	#define LISS_X_OFF (BFX_BMAP_WIDTH - BFX_LMAP_SIZE / 2) / 4
	#define LISS_Y_OFF (BFX_BMAP_HEIGHT - BFX_LMAP_SIZE / 2) / 2
	
	pre_lxs = RSE_alloc(LISS_LUT_LEN * sizeof(s16));
	pre_lys = RSE_alloc(LISS_LUT_LEN * sizeof(s16));

	s16 ox = LISS_X_OFF, oy = LISS_Y_OFF;
	s32 prevbeat = 0;
	fix32 kickinc = 0, ktime = 0;
	s16 easeout = 0;

	for(s32 i = 0; i < LISS_LUT_LEN; ++i)
	{
		s32 time = i * FRAME_LEN;
		
		if (time - prevbeat >= 2 * KICK_LEN)
		{
			kickinc = KICK_LEN / 16;
			prevbeat = time;
		}
		
		kickinc = kickinc - (kickinc >> 3);
		ktime = fix32Add(ktime, kickinc);
		time = fix32Add(time, ktime);
		
		fix32 szmul;
			
		if (time > 6 * KICK_LEN)
		{
			szmul = fix32Sub(FIX32(1.0), (time - 6 * KICK_LEN) >> 1);
			szmul = max(szmul, FIX32(0.0));
		}
		else
		{
			szmul = time >> 1;
			szmul = min(szmul, FIX32(1.0));
		}
		
		if (time > 8 * KICK_LEN)
		{
			oy = LISS_Y_OFF - easing_table[easeout];
			if (easeout < EASING_TABLE_LEN / 2)
				easeout += 5;
		}

		pre_lxs[i] = (fix32Mul(sinFix32(time), szmul) >> 4) + ox;
		pre_lys[i] = (cosFix32((time >> 1) + (time >> 2)) >> 4) + oy;
	}
		
	//KDebug_StopTimer();
}

void cave_screen(u32 start, u32 end)
{
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);
	
	VDP_setBackgroundColor(0);
	VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);

	for(s16 i = 0; i < SCREEN_TILE_WIDTH; i+=4)
		VDP_drawImageEx(PLAN_A, &cave_gradient, TILE_ATTR_FULL(PAL0, 0, 0, 0, vramIndex), i, 0, FALSE, DMA);
	vramIndex += cave_gradient.tileset->numTile + 10;

	VDP_drawImageEx(PLAN_B, &cave_entrance, TILE_ATTR_FULL(PAL3, 1, 0, 0, vramIndex), 0, SCREEN_TILE_HEIGHT, TRUE, DMA);
	vramIndex += cave_entrance.tileset->numTile;
	
	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);
	
	VDP_waitVSync();
	VDP_setPaletteColors(0, cave_gradient.palette->data, 48);

	s16 yscroll = 0, ybob, ybobinc = 0;
#ifdef FIFTY	
	s16 frame = 0;
#endif	
	while (yscroll < EASING_TABLE_LEN)
	{
#ifdef FIFTY	
		u8 frad = framerate_adapter_inc[frame++];
		while(frad--)
#endif	
		{
			ybob = fix16Mul(cosFix16(ybobinc), ((EASING_TABLE_LEN - yscroll) >> 6));
			VDP_setVerticalScroll(PLAN_A, (easing_table[EASING_TABLE_LEN - yscroll] * ((cave_gradient.map->h << 3) - SCREEN_HEIGHT)) >> 10);
			VDP_setVerticalScroll(PLAN_B, (easing_table[yscroll] * (cave_entrance.map->h << 3)) >> 10);
			VDP_setHorizontalScroll(PLAN_B, -ybob - 4);
			yscroll += 4;
			ybobinc += 3;
		}
		
		VDP_waitVSync();
	}
	
	precalc_bump();
	
	s8 bgfade = 0;
	while (RSC_GetCurrentBlockIndex() - start < 4 * KICK_LEN)
	{
		if (RSC_GetCurrentBlockIndex() - start >= 3 * KICK_LEN && bgfade == 0)
		{
			RSE_initEasedFading(cave_gradient.palette->data, palette_black, 16);
			bgfade++;
		}

		if (RSC_GetCurrentBlockIndex() - start >= (7 * KICK_LEN / 2) && bgfade == 2)
		{
			RSE_initEasedFading(cave_entrance.palette->data, palette_black, 16);
			bgfade++;
		}
		
		if(bgfade & 1)
		{
			if (!RSE_updateEasedFading(4, 1))
				bgfade++;

			VDP_waitVSync();

			RSE_setPalette((bgfade < 3) ? PAL0 : PAL3, RSE_getEasedPalette());
		}
		else
		{
			VDP_waitVSync();
		}
	}
}

static s16 start_offset;

void palHInt(void)
{
	static s16 bgfade = 0;
	static u16 tpfade = 1;
	static u16 ctr = 0;
	static u16 *palptr = NULL;

	if((ctr++) & 1)
		return;
	
	if (!--tpfade)
	{
		palptr = pal_trans[bgfade++];
		tpfade = (!bgfade) ? FRAMES_PER_BEAT * 4 - start_offset : FRAMES_PER_BEAT * 2;
		if (bgfade >= 4) bgfade = 2;
	}
	
	*(vu16 *) GFX_CTRL_PORT = 0x8134;
	RSE_setPalette(PAL3, palptr);
#ifdef FIFTY
	palptr += framerate_adapter_inc[tpfade] << 4;
#else	
	palptr += 16;
#endif	

	FB_hInt();
}

void bump_screen(u32 start, u32 end)
{
	bumpfx_init(PLAN_A, PAL3, (const s16 *) wall_bump, (const bfx_lptr_t *) spot);

	VDP_setBackgroundColor(48);

	// hide top and bottom tile lines (208 vs 224 px) + hide rendering bugs
	
	const u32 hide_tile[24] = {
		0x11111111, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
		0x11000000, 0x11000000, 0x11000000, 0x11000000, 0x11000000, 0x11000000, 0x11000000, 0x11000000,
		0x11111111, 0x11000000, 0x11000000, 0x11000000, 0x11000000, 0x11000000, 0x11000000, 0x11000000,
	};
	
	VDP_loadTileData(hide_tile, 1024, 3, DMA);
		
	for(s16 i = 0; i < SCREEN_TILE_WIDTH; ++i)
	{
		VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 0, 0, 1), i, 0);
		VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 0, 0, 1024), i, 1);
		VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 1, 0, 1024), i, SCREEN_TILE_HEIGHT - 2);
		VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 0, 0, 1), i, SCREEN_TILE_HEIGHT - 1);
	}

	for(s16 i = 2; i < SCREEN_TILE_HEIGHT - 2; ++i)
	{
		VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 0, 0, 1025), 0, i);
		VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 0, 1, 1025), SCREEN_TILE_WIDTH - 1, i);
	}

	VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 0, 0, 1026), 0, 1);
	VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 1, 0, 1026), 0, SCREEN_TILE_HEIGHT - 2);
	VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 0, 1, 1026), SCREEN_TILE_WIDTH - 1, 1);
	VDP_setTileMapXY(PLAN_B, TILE_ATTR_FULL(PAL1, 1, 1, 1, 1026), SCREEN_TILE_WIDTH - 1, SCREEN_TILE_HEIGHT - 2);
	
	start_offset = (RSC_GetCurrentBlockIndex() - start) * FRAME_LEN_INV;
	s16 *lxs_p = pre_lxs + start_offset, *lys_p = pre_lys + start_offset;

	internalHIntCB = palHInt;

	end -= KICK_LEN / 2;
	
	while (RSC_GetCurrentBlockIndex() < end)
	{
		bumpfx_loop(*lxs_p++, *lys_p++);
	}
	
	FB_close();
} 