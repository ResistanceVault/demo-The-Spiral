#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "blendfx.h"
#include "rsc.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

#define FADEIN_LEN ((int) ((7 * 8 * FRAMES_PER_BEAT) / 8))
	
const u16 nebulaPal[16] =
{
	0,
	
	0x620,
	0xa40,
	0xc60,
	0xe80,
	0xea6,

	0x46e,
	0x0ae,
	0x2ce,
	0x6ee,
	0xaee,

	0xdee,
	0xeee,
	0xeee,
	0xeee,
	0xeee,
};

const uint8_t purpleFirePal[]={
	0,0,
	2,0,
	4,2,
	6,2,
	10,4,
	12,8,
	10,12,
	6,14,
	0,78,
	4,110,
	0,174,
	2,206,
	6,238,
	10,238,
	12,238,
	14,238,
};

extern u16 *anim_ptr;

u16 *in_lut, *in_ptr, in_frame = 0;
u16 *spr_addr;

ALWAYS_INLINE
static void palCallback(void)
{
	RSE_setPalette(PAL0, in_ptr);
	in_ptr += 16;
#ifdef FIFTY
	if (framerate_adapter_inc[in_frame++] > 1)
	{
		in_ptr += 16;
	}
#endif	
}

u16 *spr_addr_ptr, spr_frame = 0;

ALWAYS_INLINE
static void overlayCallback(void)
{
	*(vu16 *) GFX_CTRL_PORT = *spr_addr_ptr++;
}

void precalc_screen(u32 start, u32 end)
{
	//KDebug_StartTimer();
	
	vramIndex = TILE_USERINDEX;
	VDP_drawImageEx(PLAN_A, &tmss_like_intro, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, vramIndex), 0, 0, TRUE, DMA);

	#define OVER_POS_LEN ((13 * KICK_LEN) * FRAME_LEN_INV)
	
	spr_addr = RSE_alloc(OVER_POS_LEN * sizeof(u16));
	
	for (s16 i = 0; i < OVER_POS_LEN; ++i)
	{
#ifdef FIFTY
	#define OFF 1
#else		
	#define OFF 0
#endif	
		u8 vis = (i % (OFF + 8 * FRAMES_PER_BEAT)) < (29 * FRAMES_PER_BEAT / 4);

		if (i >= 32 * FRAMES_PER_BEAT || !vis)
		{
			spr_addr[i] = 0x8500 | ((VDP_getSpriteListAddress() >> 9) - 2); // point on (empty) hscroll table
		}
		else if (i >= 24 * FRAMES_PER_BEAT)
		{
			spr_addr[i] = 0x8500 | ((VDP_getSpriteListAddress() >> 9) - 0);
		}
		else if (i >= 16 * FRAMES_PER_BEAT)
		{
			spr_addr[i] = 0x8500 | ((VDP_getSpriteListAddress() >> 9) - 4);
		}
		else if (i >= 8 * FRAMES_PER_BEAT)
		{
			spr_addr[i] = 0x8500 | ((VDP_getSpriteListAddress() >> 9) - 6);
		}
		else
		{
			spr_addr[i] = 0x8500 | ((VDP_getSpriteListAddress() >> 9) - 2); // point on (empty) hscroll table
		}
	}
		
	in_lut = RSE_alloc(FADEIN_LEN * sizeof(u16) * 16);
	RSE_initEasedFading((u16 *) purpleFirePal, nebulaPal, 16);
	RSE_buildEasedFadingTable(in_lut, 6, 1, FADEIN_LEN);

	//KDebug_StopTimer();

	while (vtimer <= 3 * KICK_LEN * FRAME_LEN_INV)
	{
		VDP_waitVSync();
	}
}

void galaxy_screen(u32 start, u32 end)
{
	u8 slist_addr = VDP_getReg(5);
		
	blendfx_init(PLAN_B, PAL0, BLENDFX_FB_HEIGHT, anim, FB_INIT_TM_PRIORITY);
	
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);

	vramIndex += BLENDFX_FB_WIDTH * BLENDFX_FB_HEIGHT / 64; // let room for FB
	
	VDP_setPlanSize(64, 64);
	VDP_setHilightShadow(TRUE);
	VDP_setHScrollTableAddress(0);
	
	#define SPR_X 160
	#define SPR_Y 160
	
	spriteIndex = RSE_loadSprite(&overlay_2020, 0, SPR_X, SPR_Y, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, vramIndex), 0);
	vramIndex += overlay_2020.maxNumTile;
	VDP_updateSprites(spriteIndex, FALSE);
	DMA_doVRamCopy(VDP_getSpriteListAddress(), VDP_getSpriteListAddress() - 0xC00, spriteIndex << 3, 1);
	DMA_waitCompletion();

	spriteIndex = RSE_loadSprite(&overlay_og, 0, SPR_X, SPR_Y, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, vramIndex), 0);
	vramIndex += overlay_og.maxNumTile;
	VDP_updateSprites(spriteIndex, FALSE);
	DMA_doVRamCopy(VDP_getSpriteListAddress(), VDP_getSpriteListAddress() - 0x800, spriteIndex << 3, 1);
	DMA_waitCompletion();

	spriteIndex = RSE_loadSprite(&overlay_adf, 0, SPR_X, SPR_Y, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, vramIndex), 0);
	vramIndex += overlay_adf.maxNumTile;
	VDP_updateSprites(spriteIndex, FALSE);

	*(vu16 *) GFX_CTRL_PORT = *spr_addr;

	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);
	
	VDP_waitVSync();
	RSE_setPalette(PAL3, overlay_2020.palette->data);

	in_ptr = in_lut;
	u16 *in_lut_end = in_lut + FADEIN_LEN * 16;
	while (in_ptr < in_lut_end)
	{
		blendfx_firstHalf(palCallback, BLENDFX_FB_HEIGHT, FALSE);
		blendfx_secondHalf(palCallback, BLENDFX_FB_HEIGHT, TRUE);
	}

	s16 off = (RSC_GetCurrentBlockIndex() - start + 1) * FRAME_LEN_INV;
	spr_addr_ptr = spr_addr + off;

	u32 time = start + 8 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		blendfx_firstHalf(overlayCallback, BLENDFX_FB_HEIGHT, FALSE);
		blendfx_secondHalf(overlayCallback, BLENDFX_FB_HEIGHT, TRUE);
	}
	
	#define FRAME_LUT_LEN (5 * KICK_LEN * FRAME_LEN_INV)
	u16 **frame_lut = RSE_alloc(FRAME_LUT_LEN * sizeof(u16 *) + 8);
	u16 **frame_ptr = ALIGN_PTR(frame_lut, 3);

	time += 4 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		*frame_ptr++ = anim_ptr;
		blendfx_firstHalf(RSE_nullSub, BLENDFX_FB_HEIGHT, FALSE);
		blendfx_secondHalf(RSE_nullSub, BLENDFX_FB_HEIGHT, TRUE);
	}

	time += 2 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		anim_ptr = *--frame_ptr;
		blendfx_firstHalf(RSE_nullSub, BLENDFX_FB_HEIGHT, FALSE);
		blendfx_secondHalf(RSE_nullSub, BLENDFX_FB_HEIGHT, FALSE);
	}
	
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_drawImageEx(PLAN_A, &thespiral, TILE_ATTR_FULL(PAL2, 1, 0, 0, TILE_USERINDEX + BLENDFX_FB_WIDTH * BLENDFX_FB_HEIGHT / 64), 4, 11, TRUE, DMA);
	RSC_Set68kBusLockedFlag(FALSE);
	
	end -= FRAMES_PER_BEAT * FRAME_LEN / 3;
	
	while (RSC_GetCurrentBlockIndex() < end)
	{
		VDP_waitVSync();
	}

	VDP_setHilightShadow(FALSE);
	VDP_setReg(5, slist_addr);

	FB_close();

}
