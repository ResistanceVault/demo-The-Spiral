#include "panofx.h"

#include "fb.h"

void panofx_init(VDPPlan plan, s16 width, s16 height, u16 flags, u8 palette)
{
	FB_init(plan, palette, width, height, FB_INIT_INTERLACED | flags);
	FB_setScroll((screenWidth - width) >> 1, 0);
}

ALWAYS_INLINE
void uvmap_loop_s32(s32 offset, const u8 * pano_a, const u8 * pano_b, const u8 * tex, s16 width, s16 height)
{
	static u8 half = 0;
	
	asm volatile (
		"move.l %[tex], %%a0\n"
		"move.l %[fb], %%a1\n"
		"jsr (%[pano])"
		: : [tex] "r" (&tex[offset & ~1]), [pano] "a" (half ? pano_b : pano_a), [fb] "r" (FB_ABS_ADDR)
		: "a0", "a1", "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7"
	);
	
	if (half)
	{
		FB_uploadInterlacedEx(width, height, 2, 0b101111);
		half = 0;
	}
	else
	{
		FB_uploadInterlacedEx(width, height, 1, 0b101111);
		half = 1;
	}
}

ALWAYS_INLINE
void uvmap_loop_s32_half(const u8 * pano, const u8 * tex, s16 width, s16 height, u8 half)
{
	asm volatile (
		"move.l %[tex], %%a0\n"
		"move.l %[fb], %%a1\n"
		"jsr (%c[pano])"
		: : [tex] "r" (tex), [pano] "i" (pano), [fb] "r" (FB_ABS_ADDR)
		: "a0", "a1", "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7"
	);
	
	FB_uploadInterlacedEx(width, height, half, 0b101111);
}

ALWAYS_INLINE
void panofx_loop(const u8 * pano, const u8 * tex, s16 width, s16 height)
{
	asm volatile (
		"move.l %[tex], %%a0\n"
		"move.l %[fb], %%a1\n"
		"jsr (%c[pano])"
		: : [tex] "r" (tex), [pano] "i" (pano), [fb] "i" (FB_ABS_ADDR)
		: "a0", "a1", "a2", "a3", "a4", "a5"
	);

	FB_uploadInterlacedEx(width, height, 1, 0b101111);
}
