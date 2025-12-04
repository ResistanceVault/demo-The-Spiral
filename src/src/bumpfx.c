#include "bumpfx.h"

#include "fb.h"
#include "transition_helper.h"

static const bfx_lptr_t *bfx_lmap;
static const s16 *bfx_bmap;
static VDPPlan bfx_plan;

void bumpfx_init(VDPPlan plan, u8 palette, const s16 *bumpMap, const bfx_lptr_t *lightMap) {
	FB_init(plan, palette, BFX_LMAP_SIZE / 2, BFX_LMAP_SIZE / 2, 0);
	bfx_plan = plan;
	bfx_bmap = bumpMap;
	bfx_lmap = (const bfx_lptr_t *) &lightMap[BFX_LMAP_SIZE / 8][BFX_LMAP_SIZE / 4];

	VDP_setHIntCounter(BFX_BMAP_HEIGHT + (SCREEN_HEIGHT - BFX_BMAP_HEIGHT) / 2);
}

void bumpfx_loop(s16 lx, s16 ly) {
	s16 i;
	u8 *fbptr = (u8 *) FB_ABS_PTR;
	const s16 *bptra = &bfx_bmap[ly + lx * BFX_BMAP_HEIGHT + BFX_HMAP_Y_OFFSET];
	const s16 *bptrb = &bfx_bmap[ly + lx * BFX_BMAP_HEIGHT + BFX_BMAP_HEIGHT + BFX_HMAP_Y_OFFSET];
	const u8 *lptra = (const u8 *) bfx_lmap;
	const u8 *lptrb = (const u8 *) bfx_lmap + BFX_LMAP_SIZE;

	for (i = 0; i < BFX_LMAP_SIZE / 8; ++i) {
#if 1
#define DO_8_PX(idx)\
	asm volatile (\
		"movem.w (%[bptra])+, %%d0-%%d3\n"\
		"movem.w (%[bptrb])+, %%d4-%%d7\n"\
		"move.b %c[ioff0](%[lptra], %%d0.w), (%[fbptr])+\n"\
		"move.b %c[ioff0](%[lptrb], %%d4.w), (%[fbptr])+\n"\
		"move.b %c[ioff1](%[lptra], %%d1.w), (%[fbptr])+\n"\
		"move.b %c[ioff1](%[lptrb], %%d5.w), (%[fbptr])+\n"\
		"move.b %c[ioff2](%[lptra], %%d2.w), (%[fbptr])+\n"\
		"move.b %c[ioff2](%[lptrb], %%d6.w), (%[fbptr])+\n"\
		"move.b %c[ioff3](%[lptra], %%d3.w), (%[fbptr])+\n"\
		"move.b %c[ioff3](%[lptrb], %%d7.w), (%[fbptr])+\n"\
		: [fbptr] "+>a" (fbptr),\
			[bptra] "+>a" (bptra), [bptrb] "+>a" (bptrb)\
		: [lptra] "a" (lptra), [lptrb] "a" (lptrb),\
			[ioff0] "i" ((idx) * 4 + 0),\
			[ioff1] "i" ((idx) * 4 + 1),\
			[ioff2] "i" ((idx) * 4 + 2),\
			[ioff3] "i" ((idx) * 4 + 3)\
		: "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7"\
	);
		
#define DO_32_PX(idx)\
	DO_8_PX((idx) * 4 + 0) \
	DO_8_PX((idx) * 4 + 1) \
	DO_8_PX((idx) * 4 + 2) \
	DO_8_PX((idx) * 4 + 3)
		
		DO_32_PX(0)
		DO_32_PX(1)
		DO_32_PX(2)
		DO_32_PX(3)
		DO_32_PX(4)
		DO_32_PX(5)
		DO_32_PX(6)
		DO_32_PX(7)

#else		
		s16 j;
		for (j = 0; j < BFX_LMAP_SIZE / 2; ++j) {
			*fbptr++ = lptra[*bptra++ + j];
			*fbptr++ = lptrb[*bptrb++ + j];
		}
#endif
		lptra += BFX_LMAP_SIZE * 2;
		lptrb += BFX_LMAP_SIZE * 2;
		bptra += BFX_BMAP_HEIGHT * 2 - BFX_LMAP_SIZE / 2;
		bptrb += BFX_BMAP_HEIGHT * 2 - BFX_LMAP_SIZE / 2;
	}
	
	RSC_Set68kBusLockedFlag(TRUE);

	FB_upload(BFX_LMAP_SIZE / 2, BFX_LMAP_SIZE / 2, 0, 0);

	RSC_Set68kBusLockedFlag(FALSE);

	VDP_setHorizontalScroll(fb_plan, lx * 2);
	VDP_setVerticalScroll(fb_plan, -ly - (SCREEN_HEIGHT - BFX_BMAP_HEIGHT) / 2);
}
