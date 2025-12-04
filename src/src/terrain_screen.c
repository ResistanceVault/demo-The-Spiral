#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "terrainfx.h"
#include "terrain_hscrolls.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

#define HSCRL_DEFAULT 0xD800 // multiple of 0x0400
#define CLUT_WORD_LEN 64
#define WHITE_DUAL_PELLET 0x44444444UL

static const s16 moves[][2] = 
{
	// 1
	{56, 0},
	// 1
	{14, 1},
	{7, 0},
	{7, 1},
	{7, 0},
	{7, -1},
	{14, 0},
	// 2
	{28, -1},
	{56, 0},
	{28, 1},
	// 1
	{42, 0},
	{14, 1},
	// 1
	{42, 0},
	{14, -1},
	// 1
	{42, 0},
	{14, -1},
	// 1
	{28, 0},
	{28, -1},
	
	{32767, 0},
};

void terrain_screen(u32 start, u32 end)
{
	u8 x = 0;
#ifdef FIFTY
	s16 moves_count_prev = 0;
	u8 y = 64;
#else
	u8 y = 128;
#endif		
	s16 moves_count = 0;
	u8 moves_pos = 0;
	s8 sx = 0;

	vu32 *pl = (vu32*) GFX_CTRL_PORT;
	
	maps_addr = 0x0000; // prevent SGDK from loading font
	VDP_setHScrollTableAddress(HSCRL_DEFAULT);
	
	s16 fx_frc = (end - start + 1 + KICK_LEN / 2) * FRAME_LEN_INV / 2;
	u16 *xyt = RSE_alloc(fx_frc * sizeof(s16));
	u32 *hsc = RSE_alloc(fx_frc * sizeof(u32));
	
	u16 * xyt_ptr = xyt;
	u32 * hsc_ptr = hsc;

	for (s16 i = 0; i < fx_frc; ++i)
	{
#ifdef FIFTY
		moves_count = framerate_adapter_inv[i];
		if (moves_count - moves_count_prev >= moves[moves_pos][0])
		{
			moves_count_prev = moves_count;
#else
		moves_count++;
		if (moves_count >= moves[moves_pos][0])
		{
			moves_count = 0;
#endif		
			moves_pos++;
		}
		
		s16 m = moves[moves_pos][1];
		
		x += m;
		sx -= m + m;
		sx -= SIGNOF(sx);

		*xyt_ptr++ = (y << 8) | x;
		*hsc_ptr++ = hscroll_regs[sx & (HSCROLL_COUNT - 1)];

		y--;
	}
	
	u16 *tclut[FRAMES_PER_BEAT * 2];
	u16 tclut_ori[FRAMES_PER_BEAT * 2];

	u16 ** tclut_ptr = tclut;
	u16 *tclut_ori_ptr = tclut_ori;
	u16 *tclut_fb = (u16 *) TERRAIN_COLOR_LUT_ADDR;
	
	terrainfx_init(PLAN_A, PAL0);
	VDP_setPalette(PAL0, terrain_lut.palette->data);
	VDP_setBackgroundColor(0);
	VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE);

	terrainfx_setColorLUT(terrain_lut.image, 0, 3);

	u16 eas = 0, sft = CLUT_WORD_LEN / 4;	
	for(s16 i = 0; i < FRAMES_PER_BEAT * 2; ++i)
	{
		eas = min(CLUT_WORD_LEN + 1, eas + sft);
		sft = sft - ((sft * 3) >> 2);
		*tclut_ptr++ = &tclut_fb[eas];
		*tclut_ori_ptr++ = tclut_fb[eas];
	}

	xyt_ptr = xyt;
	hsc_ptr = hsc;
	
	while (RSC_GetCurrentBlockIndex() < start)
	{
		VDP_waitVSync();
	}

	tclut_ptr = tclut;
	tclut_ori_ptr = tclut_ori;
	u16 **tclut_end = tclut + FRAMES_PER_BEAT * 2;
	u32 time = start + 2 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < end)
	{
		terrainfx_loop(*xyt_ptr++, heightmap);

		FB_uploadInterlacedEx(TERRAIN_FB_WIDTH, TERRAIN_FB_HEIGHT, 0, 0b10000001);
		RSC_Set68kBusLockedFlag(TRUE);
		FB_uploadInterlacedEx(TERRAIN_FB_WIDTH, TERRAIN_FB_HEIGHT, 0, 0b0110);

		// Setup mid & low DMA address byte
		*pl = *hsc_ptr++;

		// Setup DMA length (in word here) &  high DMA address byte
		*pl = 0x93009700 | (TERRAIN_FB_HEIGHT << 16);

		// Enable DMA
		*pl = GFX_DMA_VRAM_ADDR(HSCRL_DEFAULT + (SCREEN_HEIGHT - TERRAIN_FB_HEIGHT) * 2);

		FB_uploadInterlacedEx(TERRAIN_FB_WIDTH, TERRAIN_FB_HEIGHT, 0, 0b1000);
		RSC_Set68kBusLockedFlag(FALSE);
		
		if (RSC_GetCurrentBlockIndex() < time)
			continue;

		* (u32 *) *tclut_ptr = * (u32 *) tclut_ori_ptr;

		tclut_ptr++;
		tclut_ori_ptr++;

		if (tclut_ptr >= tclut_end)
		{
			tclut_ptr = tclut;
			tclut_ori_ptr = tclut_ori;
		}

		* (u32 *) *tclut_ptr = WHITE_DUAL_PELLET;
	}
	
	FB_close();
	
	return;
}
