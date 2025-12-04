#include "fb.h"

VDPPlan fb_plan;
s16 fb_width;
s16 fb_height;
u16 fb_size; // in bytes
vu8 fb_readyToUpload;

extern u32 _bend;

static _voidCallback *fb_hIntSave;
static u8 fb_fullFB;

static void FB_preparePlan(u8 palette, u8 interlaced, u8 prio) {
	u16 i, j, pw, sz;
	u16* buf = FB_ABS_PTR;
	
	pw = VDP_getPlanWidth();
	
	sz = pw * (fb_height >> 3);

	memsetU16(buf, 0, sz);

	if (interlaced) {
		for (j = 0; j < (fb_height >> 3); ++j) {
			for (i = 0; i < (fb_width >> 3); ++i) {
				buf[pw * j + i] = TILE_ATTR_FULL(palette, (prio ? 1 : 0), 0, 0, FB_TILES_OFFSET + (fb_height >> 3) * i + j);
			}
		}
	} else {
		for (j = 0; j < (fb_height >> 3); ++j) {
			for (i = 0; i < (fb_width >> 3); ++i) {
				buf[pw * j + i] = TILE_ATTR_FULL(palette, (prio ? 1 : 0), 0, 0, FB_TILES_OFFSET + (fb_height >> 3) * i + j);
			}
		}
	}
	
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setTileMapData(FB_getPlanAddress(), buf, 0, sz, DMA);
	RSC_Set68kBusLockedFlag(FALSE);
}

void FB_vInt_fullFB(void) {
	fb_readyToUpload = 1;
}


void FB_hInt(void) {
	fb_readyToUpload = 1;
}

u16 FB_getPlanAddress(void) {
	switch (fb_plan.value) {
	case CONST_PLAN_A:
		return VDP_getAPlanAddress();
		break;
	case CONST_PLAN_B:
		return VDP_getBPlanAddress();
		break;
	case CONST_PLAN_WINDOW:
		return VDP_getWindowPlanAddress();
		break;
	}
	return 0;
}

void FB_MEM_init(void) {
    u32 h;
    u32 len;
    u16* heap;

    // point to end of bss (start of heap)
    h = (u32)&_bend;
    // 2 bytes aligned
    h += 1;
    h >>= 1;
    h <<= 1;

    // define heap
    heap = (u16*) h;
    
    // choose available memory to let room for framebuffer
    len = FB_ABS_ADDR - (h + sizeof(u16));
    *heap++ = len;

    // mark end of heap memory (last word) & clear alloc
    memsetU16(heap, 0, len >> 1);
}

void FB_init(VDPPlan plan, u8 palette, s16 width, s16 height, u16 flags) {
	fb_plan = plan;
	u8 en = VDP_getEnable();
	
	if (!(flags & FB_INIT_KEEP_VDP_ON))
		VDP_setEnable(FALSE); // for faster DMA
	
	fb_fullFB = flags & FB_INIT_FULL_FRAME; 
	fb_width = width;
	fb_height = height;
	fb_size = (width  * height) >> 1;

	FB_preparePlan(palette, flags & FB_INIT_INTERLACED, flags & FB_INIT_TM_PRIORITY);

	if (!(flags & FB_INIT_NO_CLEAR_FB))
	{
		FB_clear();
	}
	
	VDP_setHInterrupt(0);

	if (fb_fullFB) {
		RSE_setVIntCallback(FB_vInt_fullFB);
		fb_hIntSave = internalHIntCB;
	} else {
		VDP_setHIntCounter((screenHeight + fb_height) >> 1);
		fb_hIntSave = internalHIntCB;
		internalHIntCB = FB_hInt;
		VDP_setHInterrupt(1);
	}

	FB_setScroll(0, 0);

	if (!(flags & FB_INIT_KEEP_VDP_ON))
		VDP_setEnable(en);
}

void FB_close(void) {
	RSE_setVIntCallback(NULL);
	internalHIntCB = fb_hIntSave;
}

void FB_clear(void) {
	DMA_doVRamFill(FB_TILES_OFFSET * TILE_SIZE, fb_size, 0, 1); // clear framebuffer in VRAM
	memsetU32((u32*) FB_ABS_PTR, 0, fb_size >> 2); // clear framebuffer in WRAM
	DMA_waitCompletion();
}

void FB_setScroll(s16 x, s16 y) {
	VDP_setHorizontalScroll(fb_plan, x);
	
	if (fb_fullFB) {
		VDP_setVerticalScroll(fb_plan, y);
	} else {
		VDP_setVerticalScroll(fb_plan, y + ((fb_height - screenHeight) >> 1));
		VDP_setHIntCounter((screenHeight + fb_height) >> 1);
	}
}


#define DO_DMA_8_COLS(w, h, x)\
	if (w > (x) * 8) {\
		*pw = lenreg;\
		*pl = GFX_DMA_VRAM_ADDR(FB_TILES_OFFSET * TILE_SIZE + (x) * 4 * (h));\
		*pw = lenreg;\
		*pl = GFX_DMA_VRAM_ADDR(FB_TILES_OFFSET * TILE_SIZE + (x) * 4 * (h) + 2);\
	}
	
#define DO_DMA_32_COLS(w, h, x)\
	DO_DMA_8_COLS(w, h, (x) * 4 + 0)\
	DO_DMA_8_COLS(w, h, (x) * 4 + 1)\
	DO_DMA_8_COLS(w, h, (x) * 4 + 2)\
	DO_DMA_8_COLS(w, h, (x) * 4 + 3)
	
inline __attribute__((always_inline))
void FB_upload(s16 width, s16 height, u8 interlaced, u8 halfheight) {
	register u32 lenreg asm ("d0");
	vu16 *pw = (u16 *) GFX_CTRL_PORT;
	vu32 *pl = (u32 *) GFX_CTRL_PORT;
	u8 reg1Save = VDP_getReg(1);

	if (halfheight) height >>= 1;
	
	if (interlaced) {
		lenreg = (width * height) >> 3;
		lenreg = 0x94009300 | (lenreg & 0xff) | ((lenreg & 0xff00) << 8);
	} else {
		lenreg = 0x9300 | height;
	}

	u32 from = FB_ABS_ADDR >> 1;
			
#ifdef FB_DEBUG_LINES_LEFT	
	u16 bg = VDP_getBackgroundColor();
	*pw = 0x8708 ^ bg;
#endif
	fb_readyToUpload = 0;
	while (!fb_readyToUpload);
#ifdef FB_DEBUG_LINES_LEFT	
	*pw = 0x8700 | bg;
#endif

	*pl = 0x81349700 + ((from & 0x7f0000) >> 16); // disable display (for faster DMA no matter the VBlank state)
	*pl = 0x95009600 + ((from & 0xff) << 16) + ((from & 0xff00) >> 8);
	VDP_setAutoInc(halfheight ? 8 : 4);
	
	if(interlaced) {
		*pl = lenreg;
		*pl = GFX_DMA_VRAM_ADDR(FB_TILES_OFFSET * TILE_SIZE + ((halfheight & 2) << 1));
		*pl = lenreg;
		*pl = GFX_DMA_VRAM_ADDR(FB_TILES_OFFSET * TILE_SIZE + 2 + ((halfheight & 2) << 1));
	} else {
		DO_DMA_32_COLS(width, height, 0)
		DO_DMA_32_COLS(width, height, 1)
		DO_DMA_32_COLS(width, height, 2)
		DO_DMA_32_COLS(width, height, 3)
		DO_DMA_32_COLS(width, height, 4)
		DO_DMA_32_COLS(width, height, 5)
		DO_DMA_32_COLS(width, height, 6)
		DO_DMA_32_COLS(width, height, 7)
	}

	*pw = 0x8100 | reg1Save;
}

inline __attribute__((always_inline))
void FB_uploadInterlacedEx(s16 width, s16 height, u8 halfheight, u8 flags) {
	vu16 *pw = (u16 *) GFX_CTRL_PORT;
	vu32 *pl = (u32 *) GFX_CTRL_PORT;
	static u16 regSave = 0x8100;

	if (halfheight) height >>= 1;
	
	u32 lenreg = (width * height) >> 3;
	lenreg = 0x94009300 | (lenreg & 0xff) | ((lenreg & 0xff00) << 8);
	
	if (flags & 1)
	{
#ifdef FB_DEBUG_LINES_LEFT	
		u8 bg = VDP_getBackgroundColor();
		*pw = 0x8705;
#endif

#ifndef FIFTY
		if(flags & 32)
		{
			u8 uploadLine = (fb_fullFB ? screenHeight : VDP_getHIntCounter()) - 5;
			while(GET_VCOUNTER < uploadLine) // don't lock for too long (else underruns)
				asm volatile("nop\nnop\nnop\nnop\n");
			
			RSC_Set68kBusLockedFlag(TRUE);
		}
#endif

#ifdef FB_DEBUG_LINES_LEFT	
		*pw = 0x8708 ^ bg;
#endif
		((u8*)&regSave)[1] = VDP_getReg(0x01);
			
		u32 from = FB_ABS_ADDR >> 1;
		if((flags & 4) && !(flags & 2))
			from += width * height / 8;
		if(flags & 128)
			from += height / 2;

		VDP_setAutoInc(halfheight ? 8 : 4);

		if (!(flags & 16))
		{
			fb_readyToUpload = 0;
			while (!fb_readyToUpload);
		}
		
#ifdef FIFTY
		if(flags & 32)
		{
			RSC_Set68kBusLockedFlag(TRUE);
		}
#endif

#ifdef FB_DEBUG_LINES_LEFT	
		*pw = 0x8700 | bg;
#endif
	
		*pl = 0x81349700 + ((from & 0x7f0000) >> 16); // disable display (for faster DMA no matter the VBlank state)
		*pl = 0x95009600 + ((from & 0xff) << 16) + ((from & 0xff00) >> 8);
	}
	
	if (flags & 2)
	{
		*pl = lenreg;
		*pl = GFX_DMA_VRAM_ADDR(FB_TILES_OFFSET * TILE_SIZE + ((halfheight & 2) << 1));
	}

	if (flags & 4)
	{
		*pl = lenreg;
		*pl = GFX_DMA_VRAM_ADDR(FB_TILES_OFFSET * TILE_SIZE + 2 + ((halfheight & 2) << 1));
	}

	if(flags & 8)
	{
		*pw = regSave;
	
		if(flags & 32)
			RSC_Set68kBusLockedFlag(FALSE);
	}
}

