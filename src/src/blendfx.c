#include "blendfx.h"

#include "fb.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

u16 *anim_ptr = NULL;

static u16 *anim_data = NULL;
static u16 frame_count = 0;

NOINLINE
static void clearFB()
{
	u16 * fbclr = &FB_ABS_PTR[BLENDFX_FB_WIDTH * BLENDFX_FB_HEIGHT / 8];
	
	// clear FB
	
	asm volatile(
		"moveq #0, %%d3 \n"
		"moveq #0, %%d4 \n"
		"moveq #0, %%d5 \n"
		"moveq #0, %%d6 \n"
		"moveq #0, %%d7 \n"
		"move.l %%d3, %%a2 \n"
		"move.l %%d3, %%a3 \n"
		"move.l %%d3, %%a4 \n"
		::: "d3", "d4", "d5", "d6", "d7", "a2", "a3", "a4"
	);
	
	#define DO_1_CLEAR \
		asm volatile ( \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a4, -(%[fbc]) \n" \
			: [fbc] "+<a" (fbclr) \
		);
		
	#define DO_4_CLEAR \
		DO_1_CLEAR DO_1_CLEAR DO_1_CLEAR DO_1_CLEAR

	DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR
}

NOINLINE
static u16 * renderParts(u16 height, u16 hadd, u16 * ptr)
{
	register u16 * ptr_r asm("a3") = ptr;
	register u16 hadd_r asm("d3") = hadd;
	
	#define DO_1_COL(x) \
		asm volatile ( \
			"moveq #0, %%d5 \n" \
			"move.w #0xff80, %%d4 \n" \
			"move.l %[part], %%d2 \n" \
			"move.l %[fb], %%a4 \n " \
			"move.l #1f, %%a2 \n " \
			\
			/* this next block of code is also inlined in every particle */ \
			\
			"move.w (%[anim])+, %%d2 \n" \
			\
			"move.l %%a4, %%a0 \n" \
			"move.b %%d2, %%d5 \n" \
			"add.b %%d5, %%d5 \n" \
			"add.w %%d5, %%a0 \n" \
			\
			"and.w %%d4, %%d2 \n" \
			"or.w %%d3, %%d2 \n" \
			"move.l %%d2, %%a1 \n" \
			\
			"jmp (%%a1) \n" \
			\
			"1: \n"\
			\
			: [anim] "+a" (ptr_r) \
			: [fb] "i" (FB_ABS_ADDR + (x) * BLENDFX_HEIGHT), [part] "i" (part), [hadd] "d" (hadd_r) \
			: "d0", "d1", "d2", "d4", "d5", "a0", "a1", "a2", "a4" \
		);
				
	#define DO_5_COL(x) DO_1_COL((x * 5) + 0) DO_1_COL((x * 5) + 1) DO_1_COL((x * 5) + 2) DO_1_COL((x * 5) + 3) DO_1_COL((x * 5) + 4)

	if (height == 168)
	{
		#define BLENDFX_HEIGHT 168
		DO_5_COL(0) DO_5_COL(1) DO_5_COL(2) DO_5_COL(3) DO_5_COL(4) DO_5_COL(5) DO_5_COL(6) DO_5_COL(7)
		#undef BLENDFX_HEIGHT
	}
	else
	{
		#define BLENDFX_HEIGHT BLENDFX_FB_HEIGHT
		DO_5_COL(0) DO_5_COL(1) DO_5_COL(2) DO_5_COL(3) DO_5_COL(4) DO_5_COL(5) DO_5_COL(6) DO_5_COL(7)
		#undef BLENDFX_HEIGHT
	}
	
	return ptr_r;
}

void blendfx_init(VDPPlan plan, u8 palette, u16 height, const u8 * anim, u16 flags)
{
	FB_init(plan, palette, BLENDFX_FB_WIDTH, height, FB_INIT_INTERLACED | flags);
	FB_setScroll(0, 0);
	anim_data = (u16 *) anim;
	anim_ptr = (u16 *) anim;
	frame_count = *anim_ptr++;
}

void blendfx_firstHalf(_voidCallback *cb, u16 up_height, s8 advance)
{
	clearFB();

	u16* ptr = renderParts(up_height, 0, anim_ptr);
	if (advance) anim_ptr = ptr;

	FB_uploadInterlacedEx(BLENDFX_FB_WIDTH, up_height, 1, 0b100011);
#ifndef FIFTY
	cb();
#endif	
	FB_uploadInterlacedEx(BLENDFX_FB_WIDTH, up_height, 1, 0b101100);
#ifdef FIFTY
	cb();
#endif	
}

void blendfx_secondHalf(_voidCallback *cb, u16 up_height, s8 advance)
{
	clearFB();

	u16* ptr = renderParts(up_height, 0x40, anim_ptr);
	if (advance) anim_ptr = ptr;

	FB_uploadInterlacedEx(BLENDFX_FB_WIDTH, up_height, 2, 0b100011);
#ifndef FIFTY
	cb();
#endif	
	FB_uploadInterlacedEx(BLENDFX_FB_WIDTH, up_height, 2, 0b101100);
#ifdef FIFTY
	cb();
#endif	
}