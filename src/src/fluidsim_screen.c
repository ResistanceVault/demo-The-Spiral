#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "blendfx.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

#define FLUIDSIM_FB_HEIGHT 176

static const u16 waterPal[16] = {
	0x000,
	0x200,
	0x420,
	0x940,
	0xb60,
	0xdb0,
	0xdd0,
	0xfd6,
	0xff2,
	0xff6,
	0xffd,

	0xfff,
	0xfff,
	0xfff,
	0xfff,
	0xfff,
};

static const u16 orangePal[16] = {
	0x000,
	0x002,
	0x024,
	0x049,
	0x06b,
	0x0bd,
	0x0dd,
	0x6df,
	0x2ff,
	0x6ff,
	0xdff,

	0xfff,
	0xfff,
	0xfff,
	0xfff,
	0xfff,
};

extern u16 *anim_ptr;

u16 *pal_ptr;

ALWAYS_INLINE
static void palCallback(void)
{
	VDP_setPaletteColors(16, pal_ptr += 11, 11);
	VDP_setReg(15, 8);
}

void fluidsim_screen(u32 start, u32 end)
{
	//KDebug_StartTimer();

	u16 *pal_lut = RSE_alloc(FRAMES_PER_BEAT_RAW * 16 * sizeof(u16) * 11);
	RSE_initEasedFading(waterPal, orangePal, 11);
	RSE_buildEasedFadingTable(pal_lut, 5, 1, FRAMES_PER_BEAT_RAW * 8);
	
	//KDebug_StopTimer();

	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);
	vramIndex = TILE_USERINDEX + (BLENDFX_FB_WIDTH * BLENDFX_FB_HEIGHT) / 64;

	VDP_drawImageEx(PLAN_B, &fountain_src, TILE_ATTR_FULL(PAL0, 1, 0, 0, vramIndex), 0, 4, FALSE, DMA);
	vramIndex += fountain_src.tileset->numTile;

	VDP_drawImageEx(PLAN_B, &fountain_btm, TILE_ATTR_FULL(PAL0, 1, 0, 0, vramIndex), 0, 12, FALSE, DMA);
	vramIndex += fountain_btm.tileset->numTile;

	VDP_setBackgroundColor(16);

	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);

	blendfx_init(PLAN_A, PAL1, FLUIDSIM_FB_HEIGHT, fluidsim, 0);
	
	FB_setScroll(-2, 25);
	VDP_setHIntCounter((SCREEN_HEIGHT + FLUIDSIM_FB_HEIGHT + 6) >> 1);

	#define FRAME_LUT_LEN (8 * KICK_LEN * FRAME_LEN_INV)
	u16 **frame_lut = RSE_alloc(FRAME_LUT_LEN * sizeof(u16 *) + 8);
	u16 **frame_ptr = ALIGN_PTR(frame_lut, 3);
	*frame_ptr++ = NULL;
	*frame_ptr++ = NULL;

	while (RSC_GetCurrentBlockIndex() < start)
	{
		VDP_waitVSync();
	}
	
	VDP_setPalette(PAL0, fountain_src.palette->data);
	VDP_setPalette(PAL1, waterPal);
	u32 time = start + 8 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		*frame_ptr++ = anim_ptr;
		blendfx_firstHalf(RSE_nullSub, FLUIDSIM_FB_HEIGHT, TRUE);
		VDP_waitVSync();

		blendfx_secondHalf(RSE_nullSub, FLUIDSIM_FB_HEIGHT, TRUE);
		VDP_waitVSync();
	}

	pal_ptr = pal_lut;
	time += 3 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		anim_ptr = *--frame_ptr;
		blendfx_secondHalf(palCallback, FLUIDSIM_FB_HEIGHT, TRUE);
		VDP_waitVSync();

		anim_ptr = *--frame_ptr;
		blendfx_firstHalf(palCallback, FLUIDSIM_FB_HEIGHT, TRUE);
		VDP_waitVSync();
	}

	time += 1 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		anim_ptr = *--frame_ptr;
		if(!anim_ptr) break;

		blendfx_secondHalf(RSE_nullSub, FLUIDSIM_FB_HEIGHT, TRUE);
		VDP_waitVSync();

		anim_ptr = *--frame_ptr;
		if(!anim_ptr) break;

		blendfx_firstHalf(RSE_nullSub, FLUIDSIM_FB_HEIGHT, TRUE);
		VDP_waitVSync();
	}

	FB_close();
	
	u16 pal[32];
	memcpyU16(pal, fountain_btm.palette->data, 16);
	memcpyU16(pal + 16, orangePal, 16);

	end -= FRAMES_PER_BEAT_RAW * FRAME_LEN;
	
	RSE_initEasedFading(pal, palette_black, 32);
	while (RSC_GetCurrentBlockIndex() < end)
	{
		RSE_updateEasedFading(5, 1);
		VDP_waitVSync();
		RSE_setPalette(PAL0, RSE_getEasedPalette());
		RSE_setPalette(PAL1, RSE_getEasedPalette() + 16);
	}
}