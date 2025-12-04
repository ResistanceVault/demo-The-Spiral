#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "panofx.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

#define STARS_PANO_FB_WIDTH 320
#define STARS_PANO_FB_HEIGHT 176

#define EARTH_PANO_FB_WIDTH 192
#define EARTH_PANO_FB_HEIGHT 176

const u8 * const earth_anim_a[] =
{
	rcu_earth0000_a,
	rcu_earth0001_a,
	rcu_earth0002_a,
	rcu_earth0003_a,
	rcu_earth0004_a,
	rcu_earth0005_a,
	rcu_earth0006_a,
	rcu_earth0007_a,
	rcu_earth0008_a,
	rcu_earth0009_a,
	rcu_earth0010_a,
	rcu_earth0011_a,
	rcu_earth0012_a,
	rcu_earth0013_a,
	rcu_earth0014_a,
	rcu_earth0015_a,
	rcu_earth0016_a,
	rcu_earth0017_a,
	rcu_earth0018_a,
	rcu_earth0019_a,
	rcu_earth0020_a,
	rcu_earth0021_a,
	rcu_earth0022_a,
	rcu_earth0023_a,
	rcu_earth0024_a,
	rcu_earth0025_a,
	rcu_earth0026_a,
	rcu_earth0027_a,
	rcu_earth0028_a,
	rcu_earth0029_a,
	rcu_earth0030_a,
	rcu_earth0031_a,
	rcu_earth0032_a,
	rcu_earth0033_a,
	rcu_earth0034_a,
	rcu_earth0035_a,
	rcu_earth0036_a,
	rcu_earth0037_a,
	rcu_earth0038_a,
	rcu_earth0039_a,
	rcu_earth0040_a,
	rcu_earth0041_a,
	rcu_earth0042_a,
	rcu_earth0043_a,
	rcu_earth0044_a,
	rcu_earth0045_a,
	rcu_earth0046_a,
	rcu_earth0047_a,
	rcu_earth0048_a,
	rcu_earth0049_a,
	rcu_earth0050_a,
	rcu_earth0051_a,
	rcu_earth0052_a,
	rcu_earth0053_a,
	rcu_earth0054_a,
	rcu_earth0055_a,
	rcu_earth0056_a,
	rcu_earth0057_a,
	rcu_earth0058_a,
	rcu_earth0059_a,
};

const u8 * const earth_anim_b[] =
{
	rcu_earth0000_b,
	rcu_earth0001_b,
	rcu_earth0002_b,
	rcu_earth0003_b,
	rcu_earth0004_b,
	rcu_earth0005_b,
	rcu_earth0006_b,
	rcu_earth0007_b,
	rcu_earth0008_b,
	rcu_earth0009_b,
	rcu_earth0010_b,
	rcu_earth0011_b,
	rcu_earth0012_b,
	rcu_earth0013_b,
	rcu_earth0014_b,
	rcu_earth0015_b,
	rcu_earth0016_b,
	rcu_earth0017_b,
	rcu_earth0018_b,
	rcu_earth0019_b,
	rcu_earth0020_b,
	rcu_earth0021_b,
	rcu_earth0022_b,
	rcu_earth0023_b,
	rcu_earth0024_b,
	rcu_earth0025_b,
	rcu_earth0026_b,
	rcu_earth0027_b,
	rcu_earth0028_b,
	rcu_earth0029_b,
	rcu_earth0030_a,
	rcu_earth0031_a,
	rcu_earth0032_a,
	rcu_earth0033_a,
	rcu_earth0034_a,
	rcu_earth0035_a,
	rcu_earth0036_a,
	rcu_earth0037_a,
	rcu_earth0038_a,
	rcu_earth0039_a,
	rcu_earth0040_a,
	rcu_earth0041_a,
	rcu_earth0042_a,
	rcu_earth0043_a,
	rcu_earth0044_a,
	rcu_earth0045_a,
	rcu_earth0046_a,
	rcu_earth0047_a,
	rcu_earth0048_a,
	rcu_earth0049_a,
	rcu_earth0050_a,
	rcu_earth0051_a,
	rcu_earth0052_a,
	rcu_earth0053_a,
	rcu_earth0054_a,
	rcu_earth0055_a,
	rcu_earth0056_a,
	rcu_earth0057_a,
	rcu_earth0058_a,
	rcu_earth0059_b,
};

#define EARTH_ANIM_COUNT (sizeof(earth_anim_b) / sizeof(earth_anim_b[0]))

u16* pal_ptr;
u16 pal_inc = 0;

static void stars_vInt_B(void);
extern void FB_vInt_fullFB(void);

static void stars_vInt_A(void) {
	VDP_setVerticalScroll(PLAN_A, 0 + ((STARS_PANO_FB_HEIGHT - SCREEN_HEIGHT) >> 1));
	pal_ptr += pal_inc;
	RSE_setVIntCallback(stars_vInt_B);
}

static void stars_vInt_B(void) {
	VDP_setVerticalScroll(PLAN_A, 1 + ((STARS_PANO_FB_HEIGHT - SCREEN_HEIGHT) >> 1));
	RSE_setPalette(PAL1, pal_ptr);
	RSE_setVIntCallback(stars_vInt_A);
}

const u8 ** texLUT = NULL;

NOINLINE
void stars_loop(u32 end)
{
	u8 texStep = 0;
	while (RSC_GetCurrentBlockIndex() < end)
	{
		panofx_loop(pano, texLUT[texStep], STARS_PANO_FB_WIDTH, STARS_PANO_FB_HEIGHT);
		++texStep;
	}
}

void stars_screen(u32 start, u32 end)
{
	//KDebug_StartTimer();

	#define FAIRIE_LUT_LEN (FRAMES_PER_BEAT_RAW / 2)
	u16 *pal_lut = RSE_alloc(FAIRIE_LUT_LEN * sizeof(u16) * 16);
	u16 *pal_end = pal_lut + (FAIRIE_LUT_LEN - 1) * 16;
	RSE_initEasedFading(metal_sphere.palette->data, fairie1.palette->data, 16);
	RSE_buildEasedFadingTable(pal_lut, 2, 2, FAIRIE_LUT_LEN);
	pal_ptr = pal_lut;

	s8 rot = 0;
	u8 elev = 0;
	const u8 **texLUT = RSE_alloc((MAX_U8 + 1) * sizeof(const u8 *));
	for(s16 i = 0; i <= MAX_U8; ++i)
	{
		elev = sinFix16(i << 3) >> 2;
		texLUT[rot - MIN_S8] = &bmp_stars.image[32768 + ((((rot & 0x7f) - (elev >> 7)) << 9) | (elev << 1))];
		++rot;
	}
	
	//KDebug_StopTimer();

	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);
	
	VDP_setBackgroundColor(48);

	vramIndex = 900;
	VDP_setHorizontalScroll(PLAN_B, 1);

	VDP_drawImageEx(PLAN_B, &metal_sphere, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, vramIndex), (SCREEN_WIDTH / 8 - metal_sphere.map->w) >> 1,  (SCREEN_HEIGHT / 8 - metal_sphere.map->h) >> 1, FALSE, DMA);
	vramIndex += metal_sphere.tileset->numTile;
	
	VDP_loadTileSet(fairie1.tileset, vramIndex, DMA);
	
	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);

	panofx_init(PLAN_A, STARS_PANO_FB_WIDTH, STARS_PANO_FB_HEIGHT, 0, PAL3);
	panofx_loop(pano, texLUT[0], STARS_PANO_FB_WIDTH, STARS_PANO_FB_HEIGHT);

	RSE_setPalette(PAL0, metal_sphere.palette->data);
	RSE_setPalette(PAL3, bmp_stars.palette->data);
	
	RSE_setVIntCallback(stars_vInt_A);

	u8 texStep = 1;
	u32 time = start + 2 * KICK_LEN;
	while (RSC_GetCurrentBlockIndex() < time)
	{
		panofx_loop(pano, texLUT[texStep], STARS_PANO_FB_WIDTH, STARS_PANO_FB_HEIGHT);
		++texStep;
	}
		
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setTileMapDataRectEx(PLAN_B, fairie1.map->tilemap, TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, vramIndex), 0, ((SCREEN_HEIGHT / 8 - STARS_PANO_FB_HEIGHT / 8) >> 1) - 2, fairie1.map->w, fairie1.map->h, fairie1.map->w);
	RSC_Set68kBusLockedFlag(FALSE);

	pal_inc = 16;
	end -= FRAMES_PER_BEAT_RAW * FRAME_LEN / 3;

	while (RSC_GetCurrentBlockIndex() < end)
	{
		panofx_loop(pano, texLUT[texStep], STARS_PANO_FB_WIDTH, STARS_PANO_FB_HEIGHT);
		++texStep;
		if (pal_ptr >= pal_end)
			pal_inc = 0;
	}
	
	RSE_setVIntCallback(NULL);

	FB_close();
}

u16 *pal_ptr;

static void earth_vInt(void)
{
	RSE_setPalette(PAL3, pal_ptr);
	FB_vInt_fullFB();
}

void earth_screen(u32 start, u32 end)
{
	//KDebug_StartTimer();

	u16 *pal_lut = RSE_alloc(FRAMES_PER_BEAT_RAW * sizeof(u16) * 16);
	RSE_initHSLEasedFadeout(bmp_earth.palette->data, FIX16(0.0), FIX16(0.2), FIX16(0.5), 16);
	RSE_buildEasedFadingTable(pal_lut, 6, 2, FRAMES_PER_BEAT_RAW);
	pal_ptr = pal_lut;
	
	u16 *fade_lut = RSE_alloc((FRAMES_PER_BEAT_RAW * 4) * sizeof(u16) * 16);
	RSE_initEasedFading(&pal_lut[(FRAMES_PER_BEAT_RAW - 1) * 16], palette_black, 16);
	RSE_buildEasedFadingTable(fade_lut, 6, 2, FRAMES_PER_BEAT_RAW * 2);
	memsetU16(&fade_lut[(FRAMES_PER_BEAT_RAW * 2) * 16], 0, FRAMES_PER_BEAT_RAW * 2 * 16);
	
	//KDebug_StopTimer();

	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);
	
	VDP_setPalette(PAL1, palette_grey);
	VDP_setBackgroundColor(16);
	
	vramIndex = 800; // leave room for FB
	VDP_drawImageEx(PLAN_B, &stars, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, vramIndex), 0, 0, TRUE, DMA);
	vramIndex += stars.tileset->numTile;
	
	VDP_setVerticalScroll(PLAN_B, -7);
	
	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);

	panofx_init(PLAN_A, EARTH_PANO_FB_WIDTH, EARTH_PANO_FB_HEIGHT, FB_INIT_FULL_FRAME, PAL3);
	FB_setScroll((SCREEN_WIDTH - EARTH_PANO_FB_WIDTH) >> 1, -(SCREEN_HEIGHT - EARTH_PANO_FB_HEIGHT) >> 1);
	VDP_setPalette(PAL3, bmp_earth.palette->data);

	while (RSC_GetCurrentBlockIndex() < start)
	{
		VDP_waitVSync();
	}

	s8 offset = 0;
	u8 frame = (RSC_GetCurrentBlockIndex() - start) * FRAME_LEN_INV;	
	u32 zoomEnd = start + EARTH_ANIM_COUNT * FRAME_LEN;
	
	while (RSC_GetCurrentBlockIndex() < zoomEnd)
	{
		uvmap_loop_s32(offset + 32768 + 512, earth_anim_a[frame], earth_anim_b[frame], bmp_earth.image, EARTH_PANO_FB_WIDTH, EARTH_PANO_FB_HEIGHT);
		offset--;

#ifdef FIFTY	
		u8 frad = framerate_adapter_inc[frame];
		while(frad--)
#endif	
		{
			pal_ptr += 16;		
			if (pal_ptr >= pal_lut + FRAMES_PER_BEAT_RAW * 16)
				pal_ptr = pal_lut;
		}
		++frame;
	}

	u32 pumpStart = start + 4 * KICK_LEN;

	while (RSC_GetCurrentBlockIndex() < pumpStart)
	{
		uvmap_loop_s32(offset + 32768 + 512, earth_anim_a[EARTH_ANIM_COUNT - 1], earth_anim_b[EARTH_ANIM_COUNT - 1], bmp_earth.image, EARTH_PANO_FB_WIDTH, EARTH_PANO_FB_HEIGHT);
		offset--;
	}

	pal_ptr = pal_lut;
	u32 pumpEnd = start + 7 * KICK_LEN;

	RSE_setVIntCallback(earth_vInt);

	frame = 0;
	while (RSC_GetCurrentBlockIndex() < pumpEnd)
	{
		uvmap_loop_s32(offset + 32768 + 512, earth_anim_a[EARTH_ANIM_COUNT - 1], earth_anim_b[EARTH_ANIM_COUNT - 1], bmp_earth.image, EARTH_PANO_FB_WIDTH, EARTH_PANO_FB_HEIGHT);
		offset--;

#ifdef FIFTY	
		u8 frad = framerate_adapter_inc[frame];
		while(frad--)
#endif	
		{
			pal_ptr += 16;		
			if (pal_ptr >= pal_lut + FRAMES_PER_BEAT_RAW * 16)
				pal_ptr = pal_lut;
		}
		++frame;
	}

	pal_ptr = fade_lut;
	end -= FRAMES_PER_BEAT_RAW * FRAME_LEN / 3;

	frame = 0;
	while (RSC_GetCurrentBlockIndex() < end)
	{
		uvmap_loop_s32(offset + 32768 + 512, earth_anim_a[EARTH_ANIM_COUNT - 1], earth_anim_b[EARTH_ANIM_COUNT - 1], bmp_earth.image, EARTH_PANO_FB_WIDTH, EARTH_PANO_FB_HEIGHT);
		offset--;

#ifdef FIFTY	
		u8 frad = framerate_adapter_inc[frame];
		while(frad--)
#endif	
		{
			pal_ptr += 16;		
		}
		++frame;
	}

	RSE_setVIntCallback(NULL);
	
	FB_close();
}