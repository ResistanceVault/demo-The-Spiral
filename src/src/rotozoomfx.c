#include "rotozoomfx.h"

#include "fb.h"

#include <kdebug.h>

extern void FB_vInt_fullFB(void);
extern vu8 fb_readyToUpload;

static const u8 *rz_tex;

extern u16 innerLoopSMCStart;

#define DO_4_PX\
	"move.b 0x55aa(%%a0), (%[fbptr])+\n"\
	"move.b 0x55aa(%%a0), (%[fbptr])+\n"

#define DO_32_PX\
	DO_4_PX\
	DO_4_PX\
	DO_4_PX\
	DO_4_PX\
	DO_4_PX\
	DO_4_PX\
	DO_4_PX\
	DO_4_PX

__attribute__((used, noinline, section(".wram_text")))
static void innerLoop(u16 * fbptr, u16 u, u16 v, u16 xx, u16 yy)
{
	xx <<= 2;
	yy <<= 2;
	
	for (s16 x = 0; x < RZ_WIDTH / 8; ++x) {
		asm volatile (
			"move.w %[u], %%d0\n"
			"move.w %[v], -(%%sp)\n"
			"move.b (%%sp)+, %%d0\n"
		
			"lea (%[tex], %%d0.w), %%a0\n"

			"sub.w %[y], %[u]\n"
			"add.w %[x], %[v]\n"

			".global innerLoopSMCStart\n"
			"innerLoopSMCStart:\n"
		
			// one call per RZ_HEIGHT eighth
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX
			DO_32_PX

			: [fbptr] "+a" (fbptr), [u] "+d" (u), [v] "+d" (v)
			: [tex] "a" (&rz_tex[65536]), [x] "d" (xx), [y] "d" (yy)
			: "a0", "d0"
		);
	}
}

void rzfx_init(VDPPlan plan, u8 palette, const u8 *tex)
{
	FB_init(plan, palette, RZ_WIDTH, RZ_HEIGHT, FB_INIT_INTERLACED | FB_INIT_FULL_FRAME | FB_INIT_NO_CLEAR_FB | FB_INIT_KEEP_VDP_ON);
	rz_tex = tex;
}

void rzfx_vInt_B(void)
{
	RSC_Set68kBusLockedFlag(TRUE);
	*(vu16 *) GFX_CTRL_PORT = 0x8134;
	FB_uploadInterlacedEx(RZ_WIDTH, RZ_HEIGHT, 1, 0b11100);
	RSC_Set68kBusLockedFlag(FALSE);
	RSE_setVIntCallback(rzfx_vInt);
	FB_vInt_fullFB();
}

void rzfx_vInt(void)
{
	RSC_Set68kBusLockedFlag(TRUE);
	FB_uploadInterlacedEx(RZ_WIDTH, RZ_HEIGHT, 1, 0b11011);
	RSC_Set68kBusLockedFlag(FALSE);
	RSE_setVIntCallback(rzfx_vInt_B);
}

#define DO_SMC(idx, ilc)\
	asm volatile (\
		"move.w %[u], %%d0\n"\
		"move.w %[v], -(%%sp)\n"\
		"move.b (%%sp)+, %%d0\n"\
		"add.w %[x], %[u]\n"\
		"add.w %[y], %[v]\n"\
		"move.w %%d0, %c[smci](%[smcp])\n"\
		: [u] "+d" (uu), [v] "+d" (vv)\
		: [smci] "i" (((idx) * 4 + (ilc)) * 2), [smcp] "a" (&innerLoopSMCStart), [x] "d" (xx), [y] "d" (yy)\
		: "d0"\
	);

#define DO_8_SMC(idx, ilc)\
	DO_SMC((idx) * 8 + 0, ilc)\
	DO_SMC((idx) * 8 + 1, ilc)\
	DO_SMC((idx) * 8 + 2, ilc)\
	DO_SMC((idx) * 8 + 3, ilc)\
	DO_SMC((idx) * 8 + 4, ilc)\
	DO_SMC((idx) * 8 + 5, ilc)\
	DO_SMC((idx) * 8 + 6, ilc)\
	DO_SMC((idx) * 8 + 7, ilc)

ALWAYS_INLINE
void rzfx_loop(s16 cx, s16 cy, u32 coords)
{
	u16 xx = (u16) coords;
	u16 yy = (u16) (coords >> 16);
	u16 u, uu;
	u16 v, vv;
	
	u = cy << 7;
	v = cx << 8;
	uu = u - xx * RZ_HEIGHT / 4;
	vv = v - yy * RZ_HEIGHT / 4;
	
	// one incremented call per RZ_HEIGHT eighth
	DO_8_SMC( 0, 1)
	DO_8_SMC( 1, 1)
	DO_8_SMC( 2, 1)
	DO_8_SMC( 3, 1)
	DO_8_SMC( 4, 1)
	DO_8_SMC( 5, 1)
	DO_8_SMC( 6, 1)
	DO_8_SMC( 7, 1)
	DO_8_SMC( 8, 1)
	DO_8_SMC( 9, 1)
	DO_8_SMC(10, 1)
	DO_8_SMC(11, 1)

	uu = u - xx * RZ_HEIGHT / 4 - yy;
	vv = v - yy * RZ_HEIGHT / 4 + xx;

	// one incremented call per RZ_HEIGHT eighth
	DO_8_SMC( 0, 3)
	DO_8_SMC( 1, 3)
	DO_8_SMC( 2, 3)
	DO_8_SMC( 3, 3)
	DO_8_SMC( 4, 3)
	DO_8_SMC( 5, 3)
	DO_8_SMC( 6, 3)
	DO_8_SMC( 7, 3)
	DO_8_SMC( 8, 3)
	DO_8_SMC( 9, 3)
	DO_8_SMC(10, 3)
	DO_8_SMC(11, 3)

	u += yy * RZ_WIDTH / 4;
	v -= xx * RZ_WIDTH / 4;
	
	innerLoop(FB_ABS_PTR, u, v, xx, yy);

	u -= yy << 1;
	v += xx << 1;
	
	innerLoop(&FB_ABS_PTR[RZ_WIDTH * RZ_HEIGHT / 16], u, v, xx, yy);

#ifdef FB_DEBUG_LINES_LEFT	
	vu16 *pw = (u16 *) GFX_CTRL_PORT;
	u8 bg = VDP_getBackgroundColor();
	*pw = 0x8708 ^ bg;
#endif
	fb_readyToUpload = 0;
	while (!fb_readyToUpload);
#ifdef FB_DEBUG_LINES_LEFT
	*pw = 0x8700 | bg;
#endif
}

ALWAYS_INLINE
u32 rzfx_computeCoordinates(fix16 angle, fix16 zoom)
{
	fix32 f32zm = fix16ToFix32(zoom);
	u16 xx = fix32Mul(cosFix32(angle), f32zm) >> (FIX32_FRAC_BITS - 7);
	u16 yy = fix32Mul(sinFix32(angle), f32zm) >> (FIX32_FRAC_BITS - 7);
	return xx | (yy << 16);
}