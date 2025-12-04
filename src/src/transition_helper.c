#include "transition_helper.h"
#include "fb.h"

#ifdef FIFTY
	#include "../res/gfx_fifty.h"
	#define FRAMERATE 50
#else		
	#include "../res/gfx.h"
	#define FRAMERATE 60
#endif		

#define WINDOW_DEFAULT          0xD000      // multiple of 0x1000 (0x0800 in H32)
#define HSCRL_DEFAULT           0xD800      // multiple of 0x0400
#define SLIST_DEFAULT           0xDC00      // multiple of 0x0400 (0x0200 in H32)
#define APLAN_DEFAULT           0xE000      // multiple of 0x2000
#define BPLAN_DEFAULT           0xC000      // multiple of 0x2000

#define RSE_RESOL_CHANGE_TICKS 10

const u16 zero_table[ZERO_TABLE_LEN] = {0};

#ifdef FIFTY
	#define frinv(fr, x) (((x) * 60) / (fr))

	#define frinv32(fr, x)\
		frinv(fr, (x) * 32 +  0), frinv(fr, (x) * 32 +  1), frinv(fr, (x) * 32 +  2), frinv(fr, (x) * 32 +  3),\
		frinv(fr, (x) * 32 +  4), frinv(fr, (x) * 32 +  5), frinv(fr, (x) * 32 +  6), frinv(fr, (x) * 32 +  7),\
		frinv(fr, (x) * 32 +  8), frinv(fr, (x) * 32 +  9), frinv(fr, (x) * 32 + 10), frinv(fr, (x) * 32 + 11),\
		frinv(fr, (x) * 32 + 12), frinv(fr, (x) * 32 + 13), frinv(fr, (x) * 32 + 14), frinv(fr, (x) * 32 + 15),\
		frinv(fr, (x) * 32 + 16), frinv(fr, (x) * 32 + 17), frinv(fr, (x) * 32 + 18), frinv(fr, (x) * 32 + 19),\
		frinv(fr, (x) * 32 + 20), frinv(fr, (x) * 32 + 21), frinv(fr, (x) * 32 + 22), frinv(fr, (x) * 32 + 23),\
		frinv(fr, (x) * 32 + 24), frinv(fr, (x) * 32 + 25), frinv(fr, (x) * 32 + 26), frinv(fr, (x) * 32 + 27),\
		frinv(fr, (x) * 32 + 28), frinv(fr, (x) * 32 + 29), frinv(fr, (x) * 32 + 30), frinv(fr, (x) * 32 + 31),

	#define frinv64(fr, x) frinv32(fr, (x) * 2 + 0) frinv32(fr, (x) * 2 + 1)

	const u16 framerate_adapter_inv[2048] = {
		frinv64(FRAMERATE,  0) frinv64(FRAMERATE,  1) frinv64(FRAMERATE,  2) frinv64(FRAMERATE,  3)
		frinv64(FRAMERATE,  4) frinv64(FRAMERATE,  5) frinv64(FRAMERATE,  6) frinv64(FRAMERATE,  7)
		frinv64(FRAMERATE,  8) frinv64(FRAMERATE,  9) frinv64(FRAMERATE, 10) frinv64(FRAMERATE, 11)
		frinv64(FRAMERATE, 12) frinv64(FRAMERATE, 13) frinv64(FRAMERATE, 14) frinv64(FRAMERATE, 15)
		frinv64(FRAMERATE, 16) frinv64(FRAMERATE, 17) frinv64(FRAMERATE, 18) frinv64(FRAMERATE, 19)
		frinv64(FRAMERATE, 20) frinv64(FRAMERATE, 21) frinv64(FRAMERATE, 22) frinv64(FRAMERATE, 23)
		frinv64(FRAMERATE, 24) frinv64(FRAMERATE, 25) frinv64(FRAMERATE, 26) frinv64(FRAMERATE, 27)
		frinv64(FRAMERATE, 28) frinv64(FRAMERATE, 29) frinv64(FRAMERATE, 30) frinv64(FRAMERATE, 31)
	};

	#define frinc(fr, x) ((((x) * 60) / (fr)) - ((((x) - 1) * 60) / (fr)))

	#define frinc32(fr, x)\
		frinc(fr, (x) * 32 +  0), frinc(fr, (x) * 32 +  1), frinc(fr, (x) * 32 +  2), frinc(fr, (x) * 32 +  3),\
		frinc(fr, (x) * 32 +  4), frinc(fr, (x) * 32 +  5), frinc(fr, (x) * 32 +  6), frinc(fr, (x) * 32 +  7),\
		frinc(fr, (x) * 32 +  8), frinc(fr, (x) * 32 +  9), frinc(fr, (x) * 32 + 10), frinc(fr, (x) * 32 + 11),\
		frinc(fr, (x) * 32 + 12), frinc(fr, (x) * 32 + 13), frinc(fr, (x) * 32 + 14), frinc(fr, (x) * 32 + 15),\
		frinc(fr, (x) * 32 + 16), frinc(fr, (x) * 32 + 17), frinc(fr, (x) * 32 + 18), frinc(fr, (x) * 32 + 19),\
		frinc(fr, (x) * 32 + 20), frinc(fr, (x) * 32 + 21), frinc(fr, (x) * 32 + 22), frinc(fr, (x) * 32 + 23),\
		frinc(fr, (x) * 32 + 24), frinc(fr, (x) * 32 + 25), frinc(fr, (x) * 32 + 26), frinc(fr, (x) * 32 + 27),\
		frinc(fr, (x) * 32 + 28), frinc(fr, (x) * 32 + 29), frinc(fr, (x) * 32 + 30), frinc(fr, (x) * 32 + 31),

	#define frinc64(fr, x) frinc32(fr, (x) * 2 + 0) frinc32(fr, (x) * 2 + 1)

	const u8 framerate_adapter_inc[2048] = {
		frinc64(FRAMERATE,  0) frinc64(FRAMERATE,  1) frinc64(FRAMERATE,  2) frinc64(FRAMERATE,  3)
		frinc64(FRAMERATE,  4) frinc64(FRAMERATE,  5) frinc64(FRAMERATE,  6) frinc64(FRAMERATE,  7)
		frinc64(FRAMERATE,  8) frinc64(FRAMERATE,  9) frinc64(FRAMERATE, 10) frinc64(FRAMERATE, 11)
		frinc64(FRAMERATE, 12) frinc64(FRAMERATE, 13) frinc64(FRAMERATE, 14) frinc64(FRAMERATE, 15)
		frinc64(FRAMERATE, 16) frinc64(FRAMERATE, 17) frinc64(FRAMERATE, 18) frinc64(FRAMERATE, 19)
		frinc64(FRAMERATE, 20) frinc64(FRAMERATE, 21) frinc64(FRAMERATE, 22) frinc64(FRAMERATE, 23)
		frinc64(FRAMERATE, 24) frinc64(FRAMERATE, 25) frinc64(FRAMERATE, 26) frinc64(FRAMERATE, 27)
		frinc64(FRAMERATE, 28) frinc64(FRAMERATE, 29) frinc64(FRAMERATE, 30) frinc64(FRAMERATE, 31)
	};
#endif

u16 RSE_colMul(u16 A, u16 B)
{
	u32 rA, rB, gA, gB, bA, bB;
	u16 col;

	rA = (A & COL_REDMASK) >> COL_REDSFT;
	rB = (B & COL_REDMASK) >> COL_REDSFT;

	gA = (A & COL_GREENMASK) >> COL_GREENSFT;
	gB = (B & COL_GREENMASK) >> COL_GREENSFT;

	bA = (A & COL_BLUEMASK) >> COL_BLUESFT;
	bB = (B & COL_BLUEMASK) >> COL_BLUESFT;

	rA = (rA * rB) / 0xE;
	gA = (gA * gB) / 0xE;
	bA = (bA * bB) / 0xE;

	col = ((rA << COL_REDSFT) & COL_REDMASK) | ((gA << COL_GREENSFT) & COL_GREENMASK) | ((bA << COL_BLUESFT) & COL_BLUEMASK);

	return col;
}
u16 RSE_colAdd(u16 A, u16 B)
{
	u32 rA, rB, gA, gB, bA, bB;
	u16 col;

	rA = (A & COL_REDMASK) >> COL_REDSFT;
	rB = (B & COL_REDMASK) >> COL_REDSFT;

	gA = (A & COL_GREENMASK) >> COL_GREENSFT;
	gB = (B & COL_GREENMASK) >> COL_GREENSFT;

	bA = (A & COL_BLUEMASK) >> COL_BLUESFT;
	bB = (B & COL_BLUEMASK) >> COL_BLUESFT;

	rA = min(rA + rB, 0xE);
	gA = min(gA + gB, 0xE);
	bA = min(bA + bB, 0xE);

	col = ((rA << COL_REDSFT) & COL_REDMASK) | ((gA << COL_GREENSFT) & COL_GREENMASK) | ((bA << COL_BLUESFT) & COL_BLUEMASK);

	return col;
}

u16 RSE_colSub(u16 A, u16 B)
{
	s32 rA, rB, gA, gB, bA, bB;
	u16 col;

	rA = (A & COL_REDMASK) >> COL_REDSFT;
	rB = (B & COL_REDMASK) >> COL_REDSFT;

	gA = (A & COL_GREENMASK) >> COL_GREENSFT;
	gB = (B & COL_GREENMASK) >> COL_GREENSFT;

	bA = (A & COL_BLUEMASK) >> COL_BLUESFT;
	bB = (B & COL_BLUEMASK) >> COL_BLUESFT;

	rA = max(rA - rB, 0x0);
	gA = max(gA - gB, 0x0);
	bA = max(bA - bB, 0x0);

	col = ((rA << COL_REDSFT) & COL_REDMASK) | ((gA << COL_GREENSFT) & COL_GREENMASK) | ((bA << COL_BLUESFT) & COL_BLUEMASK);

	return col;
}

u16 RSE_colDivInt(u16 A, u16 B)
{
	u32 rA, gA, bA;
	u16 col;

	rA = (A & COL_REDMASK) >> COL_REDSFT;
	gA = (A & COL_GREENMASK) >> COL_GREENSFT;
	bA = (A & COL_BLUEMASK) >> COL_BLUESFT;

	rA /= B;
	gA /= B;
	bA /= B;

	col = ((rA << COL_REDSFT) & COL_REDMASK) | ((gA << COL_GREENSFT) & COL_GREENMASK) | ((bA << COL_BLUESFT) & COL_BLUEMASK);

	return col;
}

u16 RSE_colLerp(u16 A, u16 B, u16 i)
{
	s32 rA, rB, gA, gB, bA, bB, nk;
	u16 col;

	rA = (A & COL_REDMASK) >> COL_REDSFT;
	rB = (B & COL_REDMASK) >> COL_REDSFT;

	gA = (A & COL_GREENMASK) >> COL_GREENSFT;
	gB = (B & COL_GREENMASK) >> COL_GREENSFT;

	bA = (A & COL_BLUEMASK) >> COL_BLUESFT;
	bB = (B & COL_BLUEMASK) >> COL_BLUESFT;

	nk = 16 - i;

	rA = ((rA * nk) + (rB * i)) >> 4;
	gA = ((gA * nk) + (gB * i)) >> 4;
	bA = ((bA * nk) + (bB * i)) >> 4;	

	col = ((rA << COL_REDSFT) & COL_REDMASK) | ((gA << COL_GREENSFT) & COL_GREENMASK) | ((bA << COL_BLUESFT) & COL_BLUEMASK);

	return col;
}

void RSE_clearAll(void)
{
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);

	VDP_setPaletteColors(0, palette_black, 64);
			
	VDP_setWindowAddress(WINDOW_DEFAULT);
	VDP_setHScrollTableAddress(HSCRL_DEFAULT);
	VDP_setSpriteListAddress(SLIST_DEFAULT);
	VDP_setAPlanAddress(APLAN_DEFAULT);
	VDP_setBPlanAddress(BPLAN_DEFAULT);
	
	VDP_setHorizontalScrollLine(PLAN_A, 0, (s16 *) zero_table, ZERO_TABLE_LEN, DMA);
	VDP_setHorizontalScrollLine(PLAN_B, 0, (s16 *) zero_table, ZERO_TABLE_LEN, DMA);
	VDP_setVerticalScrollTile(PLAN_A, 0, (s16 *) zero_table, SCREEN_TILE_WIDTH / 2, DMA);
	VDP_setVerticalScrollTile(PLAN_B, 0, (s16 *) zero_table, SCREEN_TILE_WIDTH / 2, DMA);

	VDP_setHInterrupt(0);
	internalHIntCB = RSE_nullSub;
	RSE_setVIntCallback(NULL);

	VDP_setHilightShadow(0);
	VDP_setWindowHPos(FALSE, 0);
	VDP_setPlanSize(64, 64);
	VDP_clearPlan(PLAN_A, TRUE);
	VDP_clearPlan(PLAN_B, TRUE);	
	VDP_clearPlan(PLAN_WINDOW, TRUE);	
	VDP_updateSprites(0, FALSE);
	
	DMA_flushQueue();
	
	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);
	
	vramIndex = TILE_USERINDEX;
	spriteIndex = 0;
}

void RSE_reuploadSystemTiles(void)
{
    u16 i = 16;
    while(i--) VDP_fillTileData(i | (i << 4), TILE_SYSTEMINDEX + i, 1, TRUE);
}

void RSE_Safe_SPR_setFrame(Sprite *sprite, s16 frame)
{
	if (frame >= sprite->animation->numFrame)
	{
		SPR_setVisibility(sprite, HIDDEN);
	}
	else
	{
		SPR_setVisibility(sprite, VISIBLE);
		SPR_setFrame(sprite, frame);
	}
}

void RSE_colorToHSL(u16 color, fix16 *hue, fix16 *sat, fix16 *lit)
{
	fix16 r = ((color >> 1) & 7) << (FIX16_FRAC_BITS - 3);
	fix16 g = ((color >> 5) & 7) << (FIX16_FRAC_BITS - 3);
	fix16 b = ((color >> 9) & 7) << (FIX16_FRAC_BITS - 3);
	
	fix16 mx = max(max(r, g), b), mn = min(min(r, g), b);

	*hue = *sat = 0;
	*lit = (mx + mn) >> 1;

	fix16 d = mx - mn;
	
	if (d)
	{
		*sat = *lit < FIX16(0.5) ? fix16Div(d, mx + mn) : fix16Div(d, FIX16(2.0) - mx - mn);
		
		if (mx == r)
			*hue = fix16Div(fix16Mul(g - b, FIX16(60.0)), d);
		else if (mx == g)
			*hue = fix16Div(fix16Mul(b - r, FIX16(60.0)), d) + FIX16(120.0);
		else
			*hue = fix16Div(fix16Mul(r - g, FIX16(60.0)), d) + FIX16(240.0);
	}
}

static fix16 hue2rgb(fix16 p, fix16 q, fix16 t)
{
	if(t < FIX16(0.0)) t += FIX16(360.0);
	if(t >= FIX16(360.0)) t -= FIX16(360.0);
	if(t < FIX16(60.0)) return p + fix16Div(fix16Mul(q - p, t), FIX16(60.0));
	if(t < FIX16(180.0)) return q;
	if(t < FIX16(240.0)) return p + fix16Div(fix16Mul(q - p, FIX16(240.0) - t), FIX16(60.0));
	return p;
}

u16 RSE_HSLToColor(fix16 hue, fix16 sat, fix16 lit)
{
	fix16 r, g, b;
	
	if (sat == 0)
	{
		r = g = b = lit;
	}
	else
	{
		fix16 q = lit < FIX16(0.5) ? fix16Mul(lit, FIX16(1.0) + sat) : (lit + sat - fix16Mul(lit, sat));
		fix16 p = (lit << 1) - q;

		r = hue2rgb(p, q, hue + FIX16(120.0));
		g = hue2rgb(p, q, hue);
		b = hue2rgb(p, q, hue - FIX16(120.0));
	}
	
	// round colors to 3 bits per component
	r += ((r & 7) >= 4 && r < 56) ? 4 : 0;
	g += ((g & 7) >= 4 && g < 56) ? 4 : 0;
	b += ((b & 7) >= 4 && b < 56) ? 4 : 0;
	
	return (r >> (FIX16_FRAC_BITS - 3 - 1)) | ((g >> (FIX16_FRAC_BITS - 3)) << 5) | ((b >> (FIX16_FRAC_BITS - 3)) << 9);
}

void RSE_nullSub(void)
{
	
}

void RSE_logFPS(void)
{
	KLog_U1("f ", getFPS());
}

static _voidCallback *vInt_Callback;

void RSE_raw_vInt(void)
{
	vtimer++;
	vInt_Callback();
}

void RSE_setVIntCallback(_voidCallback cb)
{
	if(cb)
		vInt_Callback = cb;
	else
		vInt_Callback = RSE_nullSub;
}

s16 RSE_isVIntCallbackUsed(void)
{
	return vInt_Callback != RSE_nullSub;
}

void RSE_init(void)
{
	vtimer = 0;
	RSE_setVIntCallback(NULL);
	internalVIntCB = RSE_raw_vInt;
	
	for(s16 i = 0; i < 30; ++i)
		VDP_waitVSync();

	DMA_setAutoFlush(FALSE);
	DMA_setMaxTransferSize(0);
#ifdef FIFTY
	if (SYS_isNTSC())
#else		
	if (SYS_isPAL())
#endif		
	{
		VDP_drawImageEx(PLAN_B, &galaxy, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TILE_USERINDEX), 0, 0, TRUE, CPU);
		VDP_drawImageEx(PLAN_A, &ensure_hertz, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USERINDEX + galaxy.tileset->numTile), 10, 15, TRUE, CPU);
		for(;;)
			VDP_waitVSync();
	}

	extern DMAOpInfo *dmaQueues;
	MEM_free(dmaQueues);
	FB_MEM_init();
	RSE_initAlloc(RSE_ALLOC_BUFFER_SIZE);
}


fix16 ef_int_pal[64][8] = {{0}};
u16 ef_pal[64] = {0};
u16 ef_numcol = 0;

static ALWAYS_INLINE u16 updateEasedFading(u16 *pal, u16 shift, s16 inc)
{
	u16 do_pal = 0;
	
	for(s16 i = 0; i < ef_numcol; i++)
	{
		fix16 hi = ef_int_pal[i][0] - ef_int_pal[i][3];
		fix16 si = ef_int_pal[i][1] - ef_int_pal[i][4];
		fix16 li = ef_int_pal[i][2] - ef_int_pal[i][5];

		#define DO_ONE_HSL(x) x = (x >> shift) + (x > 0 ? inc : x < 0 ? -inc : 0)

		DO_ONE_HSL(hi); DO_ONE_HSL(si); DO_ONE_HSL(li);

		ef_int_pal[i][3] += hi;
		ef_int_pal[i][4] += si;
		ef_int_pal[i][5] += li;

		pal[i] = RSE_HSLToColor(ef_int_pal[i][3], ef_int_pal[i][4], ef_int_pal[i][5]);

		do_pal |= (pal[i] ^ (u16) ef_int_pal[i][7]);
	}

	return !!(do_pal & VDPPALETTE_COLORMASK);
}

void RSE_initEasedFading(const u16 *palsrc, const u16 *paldst, u16 numcol)
{
	ef_numcol = numcol;
	
	for(s16 i = 0; i < ef_numcol; ++i)
	{
		fix16 h, s, l;
		RSE_colorToHSL(paldst[i], &h, &s, &l);
		ef_int_pal[i][0] = h;
		ef_int_pal[i][1] = s;
		ef_int_pal[i][2] = l;
		RSE_colorToHSL(palsrc[i], &h, &s, &l);
		ef_int_pal[i][3] = h;
		ef_int_pal[i][4] = s;
		ef_int_pal[i][5] = l;

		ef_pal[i] = palsrc[i];
		ef_int_pal[i][7] = paldst[i];
	}
}

void RSE_initHSLEasedFadein(const u16 *paldst, fix16 hue, fix16 sat, fix16 lit, u16 numcol)
{
	ef_numcol = numcol;
	
	for(s16 i = 0; i < ef_numcol; ++i)
	{
		fix16 h, s, l;
		RSE_colorToHSL(paldst[i], &h, &s, &l);
		ef_int_pal[i][0] = h;
		ef_int_pal[i][1] = s;
		ef_int_pal[i][2] = l;
		ef_int_pal[i][3] = max(FIX16(-360.0), min(FIX16(360.0), h + hue));
		ef_int_pal[i][4] = max(FIX16(0.0), min(FIX16(0.95), s + sat));
		ef_int_pal[i][5] = max(FIX16(0.0), min(FIX16(0.95), l + lit));

		ef_pal[i] = RSE_HSLToColor(ef_int_pal[i][3], ef_int_pal[i][4], ef_int_pal[i][5]);
		ef_int_pal[i][7] = paldst[i];
	}
}

void RSE_initHSLEasedFadeout(const u16 *palsrc, fix16 hue, fix16 sat, fix16 lit, u16 numcol)
{
	ef_numcol = numcol;
	
	for(s16 i = 0; i < ef_numcol; ++i)
	{
		fix16 h, s, l;
		RSE_colorToHSL(palsrc[i], &h, &s, &l);
		ef_int_pal[i][0] = max(FIX16(-360.0), min(FIX16(360.0), h + hue));
		ef_int_pal[i][1] = max(FIX16(0.0), min(FIX16(0.95), s + sat));
		ef_int_pal[i][2] = max(FIX16(0.0), min(FIX16(0.95), l + lit));
		ef_int_pal[i][3] = h;
		ef_int_pal[i][4] = s;
		ef_int_pal[i][5] = l;

		ef_pal[i] = palsrc[i];
		ef_int_pal[i][7] = RSE_HSLToColor(ef_int_pal[i][0], ef_int_pal[i][1], ef_int_pal[i][2]);
	}
}

ALWAYS_INLINE u16 RSE_updateEasedFading(u16 shift, s16 inc)
{
	return updateEasedFading(ef_pal, shift, inc);
}

ALWAYS_INLINE void RSE_buildEasedFadingTable(u16 *output, u16 shift, s16 inc, u16 numframes)
{
	u16 do_pal = TRUE;
	
	for(s16 i = 0; i < numframes; i++)
	{
		if (!do_pal)
		{
			memcpyU16(output, &output[-ef_numcol], ef_numcol);
		}
		else
		{
			do_pal = updateEasedFading(output, shift, inc);
		}
	
		output += ef_numcol;
	}
}

ALWAYS_INLINE u16 *RSE_getEasedPalette(void)
{
	return ef_pal;
}


ALWAYS_INLINE void RSE_setPalette(u16 pal, const u16 *data)
{
	vu16 *pw = (vu16*) GFX_CTRL_PORT;
	vu32 *pl = (vu32*) GFX_CTRL_PORT;

	u16 inc = VDP_getReg(15);

	*pw = 0x8f02; // set increment
	*pl = GFX_WRITE_CRAM_ADDR(pal << 5);

	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));
	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));
	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));
	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));

	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));
	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));
	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));
	asm volatile ("move.l (%[from])+, (%[dl])" : [from] "+>a" (data) : [dl] "a" (GFX_DATA_PORT));
	
	*pw = 0x8f00 | inc; // restore prev increment
}


static u8* alloc_base = NULL;
static u8* alloc_pos = NULL;
static u16 alloc_size = 0;

void RSE_initAlloc(u16 size)
{
	alloc_size = size;
	alloc_base = MEM_alloc(alloc_size);
	
	RSE_resetAlloc();
}

void * RSE_alloc(u16 size)
{
	void * p = alloc_pos;
	
	alloc_pos = ALIGN_PTR(alloc_pos + size, 2); 
	
	if(((u32) alloc_pos - (u32) alloc_base) > alloc_size)
		SYS_die("RSE_alloc() out of memory!");
	
	return p;
}

void RSE_resetAlloc(void)
{
	alloc_pos = alloc_base;
}

u16 RSE_loadSprite(const SpriteDefinition *spriteDef, u8 startSprite, s16 x, s16 y, u16 attribut, u8 flags)
{
	AnimationFrame *frm = spriteDef->animations[0]->frames[0];
	
	VDP_loadTileSet(frm->tileset, attribut & 0x7ff, DMA);
	
	for(u8 i = 0; i < frm->numSprite; ++i)
	{
		VDPSprite * vs = &vdpSpriteCache[startSprite + i];
		VDPSpriteInf *vi = frm->vdpSpritesInf[i];
		
		vs->x = vi->x + x + 128;
		vs->size = vi->size;
		vs->link = startSprite + i + 1;
		vs->y = vi->y + y + 128;
		vs->attribut = attribut;
		attribut += vi->numTile;
	}
	
	if (startSprite && (flags & RSE_SPRITE_FLAG_BACKWARD_LINK))
		vdpSpriteCache[startSprite - 1].link = startSprite; // continue list
	
	vdpSpriteCache[startSprite + frm->numSprite - 1].link = 0; // terminate list
	
	return frm->numSprite;
}