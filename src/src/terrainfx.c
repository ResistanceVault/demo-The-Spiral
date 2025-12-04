#include "terrainfx.h"

#include "fb.h"

#define USE_FIXED_PERSPECTIVE

NOINLINE
void clearFB(void)
{
	u16 *fbclr = &FB_ABS_PTR[(TERRAIN_FB_WIDTH + 2) * TERRAIN_FB_HEIGHT / 4];

	asm volatile(
		"moveq #0, %%d3 \n"
		"moveq #0, %%d4 \n"
		"moveq #0, %%d5 \n"
		"moveq #0, %%d6 \n"
		"moveq #0, %%d7 \n"
		"move.l %%d3, %%a2 \n"
		"move.l %%d3, %%a3 \n"
		"move.l %%d3, %%a4 \n"
		"move.l %%d3, %%a5 \n"
		::: "d3", "d4", "d5", "d6", "d7", "a2", "a3", "a4", "a5"
	);
	
	#define DO_1_CLEAR \
		asm volatile ( \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			: [fbc] "+<a" (fbclr) \
		);
		
	#define DO_H_CLEAR \
		asm volatile ( \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			"movem.l %%d3-%%d7/%%a2-%%a5, -(%[fbc]) \n" \
			: [fbc] "+<a" (fbclr) \
		);
		
	#define DO_4_CLEAR \
		DO_1_CLEAR DO_1_CLEAR DO_1_CLEAR DO_1_CLEAR

	DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR DO_4_CLEAR
	DO_1_CLEAR DO_1_CLEAR DO_1_CLEAR DO_H_CLEAR
}

void terrainfx_init(VDPPlan plan, u8 palette)
{
	FB_init(plan, palette, TERRAIN_FB_WIDTH, TERRAIN_FB_HEIGHT, FB_INIT_INTERLACED);
	FB_setScroll((screenWidth - TERRAIN_FB_WIDTH) >> 1, 0);
}

void terrainfx_setColorLUT(const u8 *color_lut, u16 line_a, u16 line_b)
{
	u8 *clut = (u8 *) &color_lut[0];
	u16 *tclut = (u16 *) TERRAIN_COLOR_LUT_ADDR;
	for (u16 i = 0; i < 64; ++i)
		tclut[63 - i] = clut[i + (line_a << 6)] + (clut[i + (line_b << 6)] << 8);
}

ALWAYS_INLINE
void terrainfx_loop(u16 dxy, const u8 *height_map)
{
	u16 *hmp;
	
	// clear FB

	clearFB();
	
	// plot the terrain
	
	#define DO_OFF(x, y) (8L + TERRAIN_FB_HEIGHT - TERRAIN_DEPTH + TERRAIN_FB_HEIGHT * ((x) >> 1) + TERRAIN_FB_HEIGHT * (TERRAIN_FB_WIDTH / 8) * ((x) & 1) + (y)) * 2
#ifdef USE_FIXED_PERSPECTIVE
	#define DO_PERSP(x, y) DO_OFF(((x) - TERRAIN_WIDTH / 2) * (26 * TERRAIN_DEPTH + 6 * (y)) / (TERRAIN_DEPTH * 31) + TERRAIN_FB_WIDTH / 8, (y))
#else
	#define DO_PERSP(x, y) DO_OFF((x) - TERRAIN_WIDTH / 2 + TERRAIN_FB_WIDTH / 8, (y))
#endif
	
	#define DO_6_PX(x, y) \
		asm volatile( \
			"movem.w (%[hmp])+, %%a0-%%a5 \n" \
			: [hmp] "+a" (hmp) : : "a0", "a1", "a2", "a3", "a4", "a5"); \
		if (DO_PERSP((x) + 1, (y)) != DO_PERSP((x) + 0, (y))) \
			asm volatile( "move.w (%%a0), %c[xx](%%a0) \n"  : : [xx] "i" (DO_PERSP((x) + 0, (y)))); \
		if (DO_PERSP((x) + 2, (y)) != DO_PERSP((x) + 1, (y))) \
			asm volatile( "move.w (%%a1), %c[xx](%%a1) \n"  : : [xx] "i" (DO_PERSP((x) + 1, (y)))); \
		if (DO_PERSP((x) + 3, (y)) != DO_PERSP((x) + 2, (y))) \
			asm volatile( "move.w (%%a2), %c[xx](%%a2) \n"  : : [xx] "i" (DO_PERSP((x) + 2, (y)))); \
		if (DO_PERSP((x) + 4, (y)) != DO_PERSP((x) + 3, (y))) \
			asm volatile( "move.w (%%a3), %c[xx](%%a3) \n"  : : [xx] "i" (DO_PERSP((x) + 3, (y)))); \
		if (DO_PERSP((x) + 5, (y)) != DO_PERSP((x) + 4, (y))) \
			asm volatile( "move.w (%%a4), %c[xx](%%a4) \n"  : : [xx] "i" (DO_PERSP((x) + 4, (y)))); \
		if (DO_PERSP((x) + 6, (y)) != DO_PERSP((x) + 5, (y))) \
			asm volatile( "move.w (%%a5), %c[xx](%%a5) \n"  : : [xx] "i" (DO_PERSP((x) + 5, (y))));

	#define DO_6_PX_CH(x, y, f, l) \
		asm volatile( \
			"movem.w (%[hmp])+, %%a0-%%a5 \n" \
			: [hmp] "+a" (hmp) : : "a0", "a1", "a2", "a3", "a4", "a5"); \
		if (DO_PERSP((x) + 1, (y)) != DO_PERSP((x) + 0, (y)) && (f)) \
			asm volatile( "move.w (%%a0), %c[xx](%%a0) \n"  : : [xx] "i" (DO_PERSP((x) + 0, (y)))); \
		if (DO_PERSP((x) + 2, (y)) != DO_PERSP((x) + 1, (y)) && (f)) \
			asm volatile( "move.w (%%a1), %c[xx](%%a1) \n"  : : [xx] "i" (DO_PERSP((x) + 1, (y)))); \
		if (DO_PERSP((x) + 3, (y)) != DO_PERSP((x) + 2, (y))) \
			asm volatile( "move.w (%%a2), %c[xx](%%a2) \n"  : : [xx] "i" (DO_PERSP((x) + 2, (y)))); \
		if (DO_PERSP((x) + 4, (y)) != DO_PERSP((x) + 3, (y))) \
			asm volatile( "move.w (%%a3), %c[xx](%%a3) \n"  : : [xx] "i" (DO_PERSP((x) + 3, (y)))); \
		if (DO_PERSP((x) + 5, (y)) != DO_PERSP((x) + 4, (y)) && (l)) \
			asm volatile( "move.w (%%a4), %c[xx](%%a4) \n"  : : [xx] "i" (DO_PERSP((x) + 4, (y)))); \
		if (DO_PERSP((x) + 6, (y)) != DO_PERSP((x) + 5, (y)) && (l)) \
			asm volatile( "move.w (%%a5), %c[xx](%%a5) \n"  : : [xx] "i" (DO_PERSP((x) + 5, (y))));

	#define DO_1_COL(y) \
		hmp = &((u16 *)height_map)[(u16)(dxy + (y) * 256)]; \
		DO_6_PX_CH(0, (y), 0, 1) \
		DO_6_PX( 6, (y)) DO_6_PX(12, (y)) DO_6_PX(18, (y)) DO_6_PX(24, (y)) \
		DO_6_PX(30, (y)) DO_6_PX(36, (y)) DO_6_PX(42, (y)) DO_6_PX(48, (y)) DO_6_PX(54, (y)) \
		DO_6_PX(60, (y)) DO_6_PX(66, (y)) \
		DO_6_PX_CH(72, (y), 1, 0)

	#define DO_4_COL(y) \
		DO_1_COL((y) * 4 + 0) DO_1_COL((y) * 4 + 1) DO_1_COL((y) * 4 + 2) DO_1_COL((y) * 4 + 3)

	DO_4_COL(0) DO_4_COL(1) DO_4_COL(2) DO_4_COL(3) DO_4_COL(4) DO_4_COL(5) DO_4_COL(6) DO_4_COL(7)
	DO_4_COL(8) DO_4_COL(9) DO_4_COL(10) DO_4_COL(11) DO_4_COL(12) DO_4_COL(13) DO_4_COL(14) DO_4_COL(15)
	DO_4_COL(16) DO_4_COL(17) DO_4_COL(18) DO_4_COL(19)
	
	// upload FB

//	FB_uploadInterlacedEx(TERRAIN_FB_WIDTH, TERRAIN_FB_HEIGHT, 0, 0b0001);
//	RSC_Set68kBusLockedFlag(TRUE);
//	FB_uploadInterlacedEx(TERRAIN_FB_WIDTH, TERRAIN_FB_HEIGHT, 0, 0b1110);
//	RSC_Set68kBusLockedFlag(FALSE);
//	FB_uploadInterlacedEx(TERRAIN_FB_WIDTH, TERRAIN_FB_HEIGHT, 0, 0b1111);
}