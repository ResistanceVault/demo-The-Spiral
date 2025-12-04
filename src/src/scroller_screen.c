#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "panofx.h"
#include "wave_a.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

#define SCROLLER_FB_WIDTH 320
#define SCROLLER_FB_HEIGHT 168

#define SCROLLER_FB_WIDTH_2 160
#define SCROLLER_FB_HEIGHT_2 208

static void scroller_preparePlan(u8 palette) {
	u16 i, j, pw, sz;
	u16* buf;
	
	pw = VDP_getPlanWidth();
	sz = pw * (SCROLLER_FB_HEIGHT_2 / 8);
	
	buf = (u16*)RSE_alloc(sz << 1);
	memsetU16(buf, 0, sz);
	
	for (j = 0; j < (SCROLLER_FB_HEIGHT_2 / 8); ++j) {
		for (i = 0; i < (SCROLLER_FB_WIDTH_2 / 4); ++i) {
			if (i >= (SCROLLER_FB_WIDTH_2 / 8)) {
				buf[pw * j + i] = TILE_ATTR_FULL(palette, 0, 0, 1, FB_TILES_OFFSET + (SCROLLER_FB_HEIGHT_2 / 8) * ((SCROLLER_FB_WIDTH_2 / 4) - 1 - i) + j);
			} else {
				buf[pw * j + i] = TILE_ATTR_FULL(palette, 0, 0, 0, FB_TILES_OFFSET + (SCROLLER_FB_HEIGHT_2 / 8) * i + j);
			}
		}
	}
	
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setTileMapData(FB_getPlanAddress(), buf, 0, sz, TRUE);
	RSC_Set68kBusLockedFlag(FALSE);
}

void scroller_screen(u32 start, u32 end)
{
	//KDebug_StartTimer();

	u16 *pal_lut = RSE_alloc(FRAMES_PER_BEAT_RAW * 2 * sizeof(u16) * 16);
	RSE_initHSLEasedFadeout(bmp_lava.palette->data, 0, FIX16(-0.8), FIX16(-1.0), 16);
	RSE_buildEasedFadingTable(pal_lut, 6, 1, FRAMES_PER_BEAT_RAW * 2);

	#define FAIRIE_LUT_LEN (FRAMES_PER_BEAT_RAW)
	u16 *fairie_lut = RSE_alloc(FAIRIE_LUT_LEN * sizeof(u16) * 16);
	u16 *fairie_end = fairie_lut + (FAIRIE_LUT_LEN - 1) * 16;
	RSE_initEasedFading(bmp_lava.palette->data, fairie2.palette->data, 16);
	RSE_buildEasedFadingTable(fairie_lut, 3, 1, FAIRIE_LUT_LEN);
	
	u16 alloc = (end - start + 1) * FRAME_LEN_INV + 1;
	const u8 **tex_lut = RSE_alloc(alloc * sizeof(u8 *));
	const u8 **tex_pos = tex_lut;

	u8 adv = 0;
	u16 sind = 0;
	s16 frIdx = 0;
	u16 offset;
	for (u16 i = 0; i < alloc; ++i)
	{
		offset = sind + adv;

		tex_pos[i] = &bmp_lava.image[(offset + 32768L) & ~1L];
		
		sind = sintab16[frIdx & 1023] << 8;
		sind = (sind & 0xff00) | ((sintab16[((frIdx + 256) << 0) & 1023] >> 1) & 0x00fe);

		adv -= 2;

		frIdx += 4;
	}

	//KDebug_StopTimer();

	panofx_init(PLAN_A, SCROLLER_FB_WIDTH, SCROLLER_FB_HEIGHT, 0, PAL3);
	uvmap_loop_s32_half(wave_a, *tex_pos++, SCROLLER_FB_WIDTH, SCROLLER_FB_HEIGHT, 1);
	uvmap_loop_s32_half(rcu_wave_b, *tex_pos++, SCROLLER_FB_WIDTH, SCROLLER_FB_HEIGHT, 2);

	while (RSC_GetCurrentBlockIndex() < start)
	{
		VDP_waitVSync();
	}

	VDP_setPalette(PAL3, bmp_lava.palette->data);
	VDP_setBackgroundColor(48);
	
	u32 time = start + 3 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		uvmap_loop_s32_half(wave_a, *tex_pos++, SCROLLER_FB_WIDTH, SCROLLER_FB_HEIGHT, 1);
		uvmap_loop_s32_half(rcu_wave_b, *tex_pos++, SCROLLER_FB_WIDTH, SCROLLER_FB_HEIGHT, 2);
	}

	time += KICK_LEN - 7 * FRAME_LEN;
	u16 *pal_ptr = pal_lut;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		uvmap_loop_s32_half(wave_a, *tex_pos++, SCROLLER_FB_WIDTH, SCROLLER_FB_HEIGHT, 1);

		RSE_setPalette(PAL3, pal_ptr);
		pal_ptr += 16;

		uvmap_loop_s32_half(rcu_wave_b, *tex_pos++, SCROLLER_FB_WIDTH, SCROLLER_FB_HEIGHT, 2);

		RSE_setPalette(PAL3, pal_ptr);
		pal_ptr += 16;
	}
	
	FB_close();
	panofx_init(PLAN_A, SCROLLER_FB_WIDTH_2, SCROLLER_FB_HEIGHT_2, 0, PAL3);
	scroller_preparePlan(PAL3);
	FB_setScroll(0, 0);

	vramIndex = TILE_USERINDEX + (SCROLLER_FB_WIDTH_2 * SCROLLER_FB_HEIGHT_2) / 64;

	RSC_Set68kBusLockedFlag(TRUE);
	VDP_clearPlan(PLAN_B, TRUE);
	VDP_drawImageEx(PLAN_B, &fairie2, TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, vramIndex), 10, 4 + SCREEN_TILE_HEIGHT, FALSE, DMA);
	RSC_Set68kBusLockedFlag(FALSE);
	
	time += 7 * FRAME_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		VDP_waitVSync();
	}

	VDP_setPalette(PAL3, bmp_lava.palette->data);
	
	u16 *fairie_ptr = fairie_lut;
	u32 fairie_time_b = start + 6 * KICK_LEN;
	u32 fairie_time_e = fairie_time_b + 19 * KICK_LEN / 6;
	u8 fairie_is_e = FALSE;
	time += 11 * KICK_LEN / 2;
	tex_pos = tex_lut + alloc - 1;
	
	auto void palVBlank(void)
	{
		if (RSC_GetCurrentBlockIndex() >= fairie_time_e && fairie_ptr >= fairie_lut)
		{
			fairie_ptr -= 16;
			if (fairie_ptr == fairie_lut)
				VDP_setVerticalScroll(PLAN_B, 0);
			RSE_setPalette(PAL1, fairie_ptr);
			fairie_is_e = TRUE;
		}

		if (!fairie_is_e && RSC_GetCurrentBlockIndex() >= fairie_time_b && fairie_ptr < fairie_end)
		{
			fairie_ptr += 16;
			VDP_setVerticalScroll(PLAN_B, -(SCREEN_HEIGHT + 40));
			RSE_setPalette(PAL1, fairie_ptr);
		}
	}
	
	RSE_setVIntCallback(palVBlank);
	
#ifdef FIFTY
	u32 prev_vtimer;
#endif		
	while (RSC_GetCurrentBlockIndex() < time)
	{
#ifdef FIFTY
		prev_vtimer = vtimer;
#endif		

		uvmap_loop_s32_half(rcu_wave_v_a, *tex_pos, SCROLLER_FB_WIDTH_2, SCROLLER_FB_HEIGHT_2, 1);
		tex_pos -= 2;

#ifdef FIFTY
		while (vtimer <= prev_vtimer + 1);
		prev_vtimer = vtimer;
#endif		

		uvmap_loop_s32_half(rcu_wave_v_b, *tex_pos, SCROLLER_FB_WIDTH_2, SCROLLER_FB_HEIGHT_2, 2);
		tex_pos -= 2;

#ifdef FIFTY
		while (vtimer <= prev_vtimer + 1);
#endif		
	}

	RSE_setVIntCallback(NULL);

	time = end - 7 * FRAME_LEN;
	pal_ptr = pal_lut;
	while (RSC_GetCurrentBlockIndex() < time)
	{
#ifdef FIFTY
		prev_vtimer = vtimer;
#endif		

		uvmap_loop_s32_half(rcu_wave_v_a, *tex_pos, SCROLLER_FB_WIDTH_2, SCROLLER_FB_HEIGHT_2, 1);
		tex_pos -= 2;

		RSE_setPalette(PAL3, pal_ptr);
		pal_ptr += 32;

#ifdef FIFTY
		while (vtimer <= prev_vtimer + 1);
		prev_vtimer = vtimer;
#endif		

		uvmap_loop_s32_half(rcu_wave_v_b, *tex_pos, SCROLLER_FB_WIDTH_2, SCROLLER_FB_HEIGHT_2, 2);
		tex_pos -= 2;

		RSE_setPalette(PAL3, pal_ptr);
		pal_ptr += 32;

#ifdef FIFTY
		while (vtimer <= prev_vtimer + 1);
#endif		
	}
	
	FB_close();
}