#include "firefx.h"

#include "fb.h"

#define SCREEN_HEIGHT 224

void FB_vInt_fullFB(void);

static void drawRandomDots(void)
{
	u32 * p  = (u32 *) (&FB_ABS_PTR[FIRE_HEIGHT + FIRE_HEIGHT - 2]);
	for(s16 i = 1; i < FIRE_WIDTH / 4; ++i)
	{
		if(!((random() & ((2 << (i >> 4)) - 1))))
		{
			*p = 0xffffffff;
		}
		p += FIRE_HEIGHT / 2;
	}
}

static void fireBlur(void)
{
	s16 i;
	
#if 1
	u8 *pori1 = &((u8 *)FB_ABS_ADDR)[2 * FIRE_HEIGHT];
	u8 *pori2 = &((u8 *)FB_ABS_ADDR)[2 * FIRE_HEIGHT + 1];
	u8 *pori3 = &((u8 *)FB_ABS_ADDR)[4 * FIRE_HEIGHT];
	u8 *pori4 = &((u8 *)FB_ABS_ADDR)[4 * FIRE_HEIGHT + 1];
	u32 zf = 0x0f0f0f0f;
	u32 fz = 0xf0f0f0f0;

#define DO_32_PX(offset)\
	asm volatile (\
		/* first column */\
		\
		/* load pixel data*/\
		"movep.l %c[xm1m](%[pori1]), %%d1\n"\
		"movep.l %c[yp1](%[pori1]), %%d2\n"\
		"move.l %%d2, %%d4\n"\
		"movep.l %c[yp2](%[pori1]), %%d3\n"\
		\
		/* precalc common value to both pixels */\
		"move.l %%d2, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"lsr.l #4, %%d2\n"\
		"and.l %[zf], %%d2\n"\
		"add.l %%d0, %%d2\n"\
		\
		/* high pixel */\
		"and.l %[zf], %%d1\n"\
		"add.l %%d2, %%d1\n"\
		"move.l %%d3, %%d0\n"\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d0, %%d1\n"\
		\
		/* load pixel data */\
		"movep.l %c[xp1p](%[pori1]), %%d0\n"\
		"move.l %%d0, %%d5\n"\
		\
		/* low pixel */\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d2, %%d0\n"\
		"and.l %[zf], %%d3\n"\
		"add.l %%d3, %%d0\n"\
		\
		/* merge pixels */\
		"lsl.l #2, %%d1\n"\
		"and.l %[fz], %%d1\n"\
		"lsr.l #2, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"or.l %%d0, %%d1\n"\
		\
		/* save pixel pair */\
		"movep.l %%d1, %c[ori](%[pori1])\n"\
		/* second column */	\
		\
		/* load pixel data*/\
		"move.l %%d5, %%d2\n"\
		"movep.l %c[yp2](%[pori2]), %%d3\n"\
		\
		/* precalc common value to both pixels */\
		"move.l %%d5, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"lsr.l #4, %%d5\n"\
		"and.l %[zf], %%d5\n"\
		"add.l %%d0, %%d5\n"\
		\
		/* high pixel */\
		"and.l %[zf], %%d4\n"\
		"add.l %%d5, %%d4\n"\
		"move.l %%d3, %%d0\n"\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d0, %%d4\n"\
		\
		/* load pixel data */\
		"movep.l %c[xp1m](%[pori2]), %%d0\n"\
		"move.l %%d0, %%d1\n"\
		/* low pixel */\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d5, %%d0\n"\
		"and.l %[zf], %%d3\n"\
		"add.l %%d3, %%d0\n"\
		\
		/* merge pixels */\
		"lsl.l #2, %%d4\n"\
		"and.l %[fz], %%d4\n"\
		"lsr.l #2, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"or.l %%d0, %%d4\n"\
		\
		/* save pixel pair */\
		"movep.l %%d4, %c[ori](%[pori2])\n"\
		/* third column */\
		\
		/* load pixel data*/\
		"move.l %%d2, %%d4\n"\
		"movep.l %c[yp2](%[pori3]), %%d3\n"\
		\
		/* precalc common value to both pixels */\
		"move.l %%d2, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"lsr.l #4, %%d2\n"\
		"and.l %[zf], %%d2\n"\
		"add.l %%d0, %%d2\n"\
		\
		/* high pixel */\
		"and.l %[zf], %%d1\n"\
		"add.l %%d2, %%d1\n"\
		"move.l %%d3, %%d0\n"\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d0, %%d1\n"\
		\
		/* load pixel data */\
		"movep.l %c[xp1p](%[pori3]), %%d0\n"\
		"move.l %%d0, %%d5\n"\
		\
		/* low pixel */\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d2, %%d0\n"\
		"and.l %[zf], %%d3\n"\
		"add.l %%d3, %%d0\n"\
		\
		/* merge pixels */\
		"lsl.l #2, %%d1\n"\
		"and.l %[fz], %%d1\n"\
		"lsr.l #2, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"or.l %%d0, %%d1\n"\
		\
		/* save pixel pair */\
		"movep.l %%d1, %c[ori](%[pori3])\n"\
		/* fourth column */	\
		\
		/* load pixel data*/\
		"movep.l %c[yp2](%[pori4]), %%d3\n"\
		\
		/* precalc common value to both pixels */\
		"move.l %%d5, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"lsr.l #4, %%d5\n"\
		"and.l %[zf], %%d5\n"\
		"add.l %%d0, %%d5\n"\
		\
		/* high pixel */\
		"and.l %[zf], %%d4\n"\
		"add.l %%d5, %%d4\n"\
		"move.l %%d3, %%d0\n"\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d0, %%d4\n"\
		\
		/* load pixel data */\
		"movep.l %c[xp1m](%[pori4]), %%d0\n"\
		/* low pixel */\
		"lsr.l #4, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"add.l %%d5, %%d0\n"\
		"and.l %[zf], %%d3\n"\
		"add.l %%d3, %%d0\n"\
		\
		/* merge pixels */\
		"lsl.l #2, %%d4\n"\
		"and.l %[fz], %%d4\n"\
		"lsr.l #2, %%d0\n"\
		"and.l %[zf], %%d0\n"\
		"or.l %%d0, %%d4\n"\
		\
		/* save pixel pair */\
		"movep.l %%d4, %c[ori](%[pori4])\n"\
		: \
		: [zf] "d" (zf), [fz] "d" (fz),\
			[pori1] "a" (pori1), [pori2] "a" (pori2), [pori3] "a" (pori3), [pori4] "a" (pori4),\
			[ori] "i" ((offset) * 2),\
			[xm1m] "i" ((1 - FIRE_HEIGHT + (offset)) * 2 - 1),\
			[xp1m] "i" ((1 + FIRE_HEIGHT + (offset)) * 2 - 1),\
			[xp1p] "i" ((1 + (offset)) * 2 + 1),\
			[yp1] "i" ((1 + (offset)) * 2),\
			[yp2] "i" ((2 + (offset)) * 2)\
		: "d0", "d1", "d2", "d3", "d4", "d5"\
	);
	
	#define DO_8_COL(idx) \
		DO_32_PX((idx) * FIRE_HEIGHT + 0x00)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x04)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x08)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x0c)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x10)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x14)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x18)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x1c)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x20)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x24)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x28)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x2c)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x30)\
		DO_32_PX((idx) * FIRE_HEIGHT + 0x34)

	for(i = 0; i < FIRE_WIDTH; i += 16)
	{
		DO_8_COL(0)
		DO_8_COL(2)
		pori1 += FIRE_HEIGHT * 8;
		pori2 += FIRE_HEIGHT * 8;
		pori3 += FIRE_HEIGHT * 8;
		pori4 += FIRE_HEIGHT * 8;
	}
	
#else		
	u16 *pori = &FB_ABS_PTR[FIRE_HEIGHT];
	u16 *pxm1, *pxp1, *pyp2;
	u16 xm1, xp1, yp2;
	u16 xm11, xp14, yp11, yp12, yp13, yp14, yp21, yp22, yp23, yp24;
	u16 acc;
	
	pxm1 = &FB_ABS_PTR[1];
	pxp1 = &FB_ABS_PTR[2 * FIRE_HEIGHT + 1];
	pyp2 = &FB_ABS_PTR[FIRE_HEIGHT + 2];
	yp11 = yp12 = yp13 = yp14 = 0;

	for(i = 0; i < FIRE_HEIGHT * FIRE_WIDTH / 4; ++i) {
		xm1 = *pxm1++;
		xp1 = *pxp1++;
		yp2 = *pyp2++;

		xm11 = xm1 & 0xf;
		xp14 = (xp1 >> 12) & 0xf;
		
		yp11 = yp21;
		yp12 = yp22;
		yp13 = yp23;
		yp14 = yp24;
		
		yp21 = yp2 & 0xf;
		yp2 >>= 4;
		yp22 = yp2 & 0xf;
		yp2 >>= 4;
		yp23 = yp2 & 0xf;
		yp2 >>= 4;
		yp24 = yp2 & 0xf;
		
		acc =  (xm11 + yp14 + yp13 + yp24) & 0x3c;
		acc <<= 4;
		acc |= (yp14 + yp13 + yp12 + yp23) & 0x3c;
		acc <<= 4;
		acc |= (yp13 + yp12 + yp11 + yp22) & 0x3c;
		acc <<= 2;
		acc |= ((yp12 + yp11 + xp14 + yp21) & 0x3c) >> 2;
		
		*pori++ = acc;
	}
#endif			
}

static void firefx_preparePlan(u8 palette) {
	u16 i, j, pw, sz;
	u16* buf;
	
	pw = VDP_getPlanWidth();
	sz = pw * (FIRE_HEIGHT / 8);
	
	buf = (u16*)RSE_alloc(sz << 1);
	memsetU16(buf, 0, sz);
	
	for (j = 0; j < (FIRE_HEIGHT / 8); ++j) {
		for (i = 0; i < (FIRE_WIDTH / 4); ++i) {
			if (i >= (FIRE_WIDTH / 8)) {
				buf[pw * j + i] = TILE_ATTR_FULL(palette, 0, 0, 1, FB_TILES_OFFSET + (FIRE_HEIGHT / 8) * ((FIRE_WIDTH / 4) - 1 - i) + j);
			} else {
				buf[pw * j + i] = TILE_ATTR_FULL(palette, 0, 0, 0, FB_TILES_OFFSET + (FIRE_HEIGHT / 8) * i + j);
			}
		}
	}
	
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setTileMapData(FB_getPlanAddress(), buf, 0, sz, TRUE);
	RSC_Set68kBusLockedFlag(FALSE);
}

void firefx_init(VDPPlan plan, u8 palette) {
	FB_init(plan, palette, FIRE_WIDTH + 8, FIRE_HEIGHT, FB_INIT_FULL_FRAME | FB_INIT_INTERLACED);
	firefx_preparePlan(palette);
	
	setRandomSeed(0x4238);
}

void firefx_loop(void) {
	fireBlur();
	drawRandomDots();

	RSC_Set68kBusLockedFlag(TRUE);
	FB_upload(FIRE_WIDTH, FIRE_HEIGHT, 0, 0);
	RSC_Set68kBusLockedFlag(FALSE);
}