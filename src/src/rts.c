#include "rts.h"
#include <string.h>
#include <kdebug.h>

// user defines
#define USE_68K_ASM
#define USE_RECYCLED_TILES // set this for encoder -c option
#define USE_RSC_AUDIO
#define USE_RSC_LOCKS // implied by USE_RSC_AUDIO
//#define USE_LZ4W
//#define USE_NO_LZ
#define FRAME_VBL_COUNT 3

// MD defines
#define SYSTILES_Y_OFF 32
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224
#define SCREEN_HZ 60

// RTS defines
#define RTS_MAGIC_ID "RTSA"

#if defined(USE_RSC_AUDIO) || defined(USE_RSC_LOCKS)
	#include "rsc.h"
#endif

static const u32 cnv_8to32_nib_tab[0x100] =
{
#define nbval(x) (15 * ((((x) & 1) << 0) | (((x) & 2) << 3) | (((x) & 4) << 6) | (((x) & 8) << 9) | \
	(((x) & 16) << 12) | (((x) & 32) << 15) | (((x) & 64) << 18) |  (((x) & 128) << 21)))

#define nbval32(x)\
	nbval((x) * 32 +  0), nbval((x) * 32 +  1), nbval((x) * 32 +  2), nbval((x) * 32 +  3),\
	nbval((x) * 32 +  4), nbval((x) * 32 +  5), nbval((x) * 32 +  6), nbval((x) * 32 +  7),\
	nbval((x) * 32 +  8), nbval((x) * 32 +  9), nbval((x) * 32 + 10), nbval((x) * 32 + 11),\
	nbval((x) * 32 + 12), nbval((x) * 32 + 13), nbval((x) * 32 + 14), nbval((x) * 32 + 15),\
	nbval((x) * 32 + 16), nbval((x) * 32 + 17), nbval((x) * 32 + 18), nbval((x) * 32 + 19),\
	nbval((x) * 32 + 20), nbval((x) * 32 + 21), nbval((x) * 32 + 22), nbval((x) * 32 + 23),\
	nbval((x) * 32 + 24), nbval((x) * 32 + 25), nbval((x) * 32 + 26), nbval((x) * 32 + 27),\
	nbval((x) * 32 + 28), nbval((x) * 32 + 29), nbval((x) * 32 + 30), nbval((x) * 32 + 31)
	
	nbval32(0UL), nbval32(1UL), nbval32(2UL), nbval32(3UL), nbval32(4UL), nbval32(5UL), nbval32(6UL), nbval32(7UL)
};

static const u32 cnv_ti_to_reg_tab[0x800] =
{
#define trval(x) GFX_WRITE_VRAM_ADDR((x) << 5)

#define trval32(x)\
	trval((x) * 32 +  0), trval((x) * 32 +  1), trval((x) * 32 +  2), trval((x) * 32 +  3),\
	trval((x) * 32 +  4), trval((x) * 32 +  5), trval((x) * 32 +  6), trval((x) * 32 +  7),\
	trval((x) * 32 +  8), trval((x) * 32 +  9), trval((x) * 32 + 10), trval((x) * 32 + 11),\
	trval((x) * 32 + 12), trval((x) * 32 + 13), trval((x) * 32 + 14), trval((x) * 32 + 15),\
	trval((x) * 32 + 16), trval((x) * 32 + 17), trval((x) * 32 + 18), trval((x) * 32 + 19),\
	trval((x) * 32 + 20), trval((x) * 32 + 21), trval((x) * 32 + 22), trval((x) * 32 + 23),\
	trval((x) * 32 + 24), trval((x) * 32 + 25), trval((x) * 32 + 26), trval((x) * 32 + 27),\
	trval((x) * 32 + 28), trval((x) * 32 + 29), trval((x) * 32 + 30), trval((x) * 32 + 31)
	
	trval32(0UL), trval32(1UL), trval32(2UL), trval32(3UL), trval32(4UL), trval32(5UL), trval32(6UL), trval32(7UL),
	trval32(8UL), trval32(9UL), trval32(10UL), trval32(11UL), trval32(12UL), trval32(13UL), trval32(14UL), trval32(15UL),
	trval32(16UL), trval32(17UL), trval32(18UL), trval32(19UL), trval32(20UL), trval32(21UL), trval32(22UL), trval32(23UL),
	trval32(24UL), trval32(25UL), trval32(26UL), trval32(27UL), trval32(28UL), trval32(29UL), trval32(30UL), trval32(31UL),
	trval32(32UL), trval32(33UL), trval32(34UL), trval32(35UL), trval32(36UL), trval32(37UL), trval32(38UL), trval32(39UL),
	trval32(40UL), trval32(41UL), trval32(42UL), trval32(43UL), trval32(44UL), trval32(45UL), trval32(46UL), trval32(47UL),
	trval32(48UL), trval32(49UL), trval32(50UL), trval32(51UL), trval32(52UL), trval32(53UL), trval32(54UL), trval32(55UL),
	trval32(56UL), trval32(57UL), trval32(58UL), trval32(59UL), trval32(60UL), trval32(61UL), trval32(62UL), trval32(63UL)
};

#ifdef USE_RSC_AUDIO
static const u32 frame_time_rsc[0x140] =
{
#define ftval(x) (x) * 26390 / (SCREEN_HZ / FRAME_VBL_COUNT * 48)

#define ftval32(x)\
	ftval((x) * 32 +  0), ftval((x) * 32 +  1), ftval((x) * 32 +  2), ftval((x) * 32 +  3),\
	ftval((x) * 32 +  4), ftval((x) * 32 +  5), ftval((x) * 32 +  6), ftval((x) * 32 +  7),\
	ftval((x) * 32 +  8), ftval((x) * 32 +  9), ftval((x) * 32 + 10), ftval((x) * 32 + 11),\
	ftval((x) * 32 + 12), ftval((x) * 32 + 13), ftval((x) * 32 + 14), ftval((x) * 32 + 15),\
	ftval((x) * 32 + 16), ftval((x) * 32 + 17), ftval((x) * 32 + 18), ftval((x) * 32 + 19),\
	ftval((x) * 32 + 20), ftval((x) * 32 + 21), ftval((x) * 32 + 22), ftval((x) * 32 + 23),\
	ftval((x) * 32 + 24), ftval((x) * 32 + 25), ftval((x) * 32 + 26), ftval((x) * 32 + 27),\
	ftval((x) * 32 + 28), ftval((x) * 32 + 29), ftval((x) * 32 + 30), ftval((x) * 32 + 31)

	ftval32(0UL), ftval32(1UL), ftval32(2UL), ftval32(3UL), ftval32(4UL), ftval32(5UL), ftval32(6UL), ftval32(7UL),
	ftval32(8UL), ftval32(9UL), /*ftval32(10UL), ftval32(11UL), ftval32(12UL), ftval32(13UL), ftval32(14UL), ftval32(15UL),
	ftval32(16UL), ftval32(17UL), ftval32(18UL), ftval32(19UL), ftval32(20UL), ftval32(21UL), ftval32(22UL), ftval32(23UL),
	ftval32(24UL), ftval32(25UL), ftval32(26UL), ftval32(27UL), ftval32(28UL), ftval32(29UL), ftval32(30UL), ftval32(31UL),
	ftval32(32UL), ftval32(33UL), ftval32(34UL), ftval32(35UL), ftval32(36UL), ftval32(37UL), ftval32(38UL), ftval32(39UL),
	ftval32(40UL), ftval32(41UL), ftval32(42UL), ftval32(43UL), ftval32(44UL), ftval32(45UL), ftval32(46UL), ftval32(47UL),
	ftval32(48UL), ftval32(49UL), ftval32(50UL), ftval32(51UL), ftval32(52UL), ftval32(53UL), ftval32(54UL), ftval32(55UL),
	ftval32(56UL), ftval32(57UL), ftval32(58UL), ftval32(59UL), ftval32(60UL), ftval32(61UL), ftval32(62UL), ftval32(63UL)*/
};
#else
static vu16 cur_vblank_idx;
static vu16 prev_vblank_idx;
#endif

static u8 stream_version;
static u8 stream_flags;

static u16 frame_width;
static u16 frame_height;
static u16 frame_size;
static u16 frame_count;
static u16 wram_buffer_size;

static u8 chunk_buffer_idx_w;
static u16 cur_frame;
static vu8 chunk_frames_pending;
static u16 chunk_frames_left;
static vu8 continue_playing;
static u32 start_time;

static u16 *frame_ptr;
static u16 *chunk_buffer;
static u16 *chunk_buffer_ptr[2];
static u8 *chunk_ptr;
static u16 *tilemap_buffer;
static u32 *tilemap_lut;
static u16 tilemap_from[3];
static u32 *tileidxs_buffer;
static u16 *tilecodes_ptr;
static u16 *tiledata_ptr;

static frameCallback_t *frameCallback;

static _voidCallback *hIntSave;
static u16 aAddrSave;
static u16 bAddrSave;
static u16 sAddrSave;
static u16 hAddrSave;

extern u32 lz4_decode(u8 *src, u8 *dest, u8 *prev_dest_end);
extern u32 lz4w_unpack_rts(const u8 *src, u8 *dest);


static u8 dummyFrameCallback(u16 cur_frame, u16 frame_count)
{
	return TRUE;
}

static void uploadTilemap(void)
{
	vu32 *plc = (u32 *) GFX_CTRL_PORT;
	vu16 *pwc = (u16 *) GFX_CTRL_PORT;
	
	*pwc = tilemap_from[0];
	*pwc = tilemap_from[1];
	*pwc = tilemap_from[2];

	register u16 lenreg asm ("d0");
	lenreg = 0x9300 | frame_width;

	u32 *lut_ptr = tilemap_lut;

	#define one_l *pwc = lenreg; *plc = *lut_ptr++;

	if (frame_height == 200 / 8)
	{
		one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; 
		one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; 
		one_l; one_l; one_l; one_l; one_l;
	}
	else if (frame_height == 176 / 8)
	{
		one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; 
		one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; one_l; 
		one_l; one_l;
	}
	else
		for (u16 y = 0; y < frame_height; ++y)
		{
			one_l;
		}
}

static void decodeTilemap(void)
{
	register u16 sff = 0x7ff;
	
	// prepare VDP access

	u16 *tilemap_ptr = tilemap_buffer;
	u32 *tileidxs_ptr = tileidxs_buffer;
	
#ifdef USE_68K_ASM
	asm volatile (
		"bra.s 1f \n"
		"2: \n"
			"move.w %%d0, (%[tm])+ \n"
		"1: \n"
			"move.w (%[f])+, %%d0 \n"
			"bmi.s 2b \n"
			"bclr #14, %%d0 \n"
			"bne.s 3f \n"
				"move.w %%d0, (%[tm])+ \n"
				"and.w %[sff], %%d0 \n"
				"add.w %%d0, %%d0 \n"
				"add.w %%d0, %%d0 \n"
				"move.l (%[tab], %%d0.w), (%[ti])+ \n"
				"bra.s 1b \n"
			"3: \n"
				"add.w %%d0, %%d0 \n"
				"beq.s 4f \n"
				"adda.w %%d0, %[tm] \n"
				"bra.s 1b \n"
		"4:"
		: [ti] "+a" (tileidxs_ptr), [tm] "+a" (tilemap_ptr), [f] "+a" (frame_ptr)
		: [tab] "a" (cnv_ti_to_reg_tab), [sff] "d" (sff)
		: "d0"
	);
#else
	u16 tmw;
	for(;;)
	{
		tmw = *frame_ptr++;
		
		if (tmw & 0x8000)
		{
			*tilemap_ptr++ = tmw;
		}
		else
		{
			if (tmw & 0x4000)
			{
				tmw &= 0x3fff;
				tilemap_ptr += tmw;

				// a skip of zero indicates end of tilemap
				if (!tmw)
					return;
			}
			else
			{
				*tilemap_ptr++ = tmw;
				*tileidxs_ptr++ = cnv_ti_to_reg_tab[tmw & sff];
			}	
		}
	}
#endif
}

static void decodeTiles(void)
{
	register u16 tc = 0x3c;
	
	// prepare VDP access

	vu32 *pld = (u32 *) GFX_DATA_PORT;
	vu32 *plc = (u32 *) GFX_CTRL_PORT;

	u16 code;
	
	u32 *tiptr = tileidxs_buffer;
	u16 *tcptr = tilecodes_ptr;
	u16 *tdptr = tiledata_ptr;
	
	for(;;)
	{
#ifdef USE_68K_ASM
	#define get_code asm volatile( \
			"move.w (%[tp])+, %[cd] \n" \
			: [tp] "+a" (tcptr), [cd] "=d" (code) \
		)
	#define set_vram_addr asm volatile( \
			"move.l (%[tp])+, (%[plc]) \n" \
			: [tp] "+a" (tiptr) : [plc] "a" (plc) \
		)
#else
	#define get_code code = *tcptr++
	#define set_vram_addr *plc = *tiptr++
#endif

		get_code;
		
		switch (code & 7)
		{
			case 0: // 1bpp tile
			{
				set_vram_addr;
		
				u32 base, plane1;
#ifdef USE_68K_ASM
				asm volatile (
					"ror.w #1, %[cd] \n"
					"move.w %[cd], %%d0 \n"
					"and.w %[tc], %%d0 \n"
					"move.l (%[tab], %%d0.w), %[base] \n"
					"ror.w #4, %[cd] \n"
					"move.w %[cd], %%d0 \n"
					"and.w %[tc], %%d0 \n"
					"move.l (%[tab], %%d0.w), %[pln1] \n"
					: [base] "=&d" (base), [pln1] "=&d" (plane1), [cd] "+d" (code)
					: [tab] "a" (cnv_4to32_tab), [tc] "d" (tc)
					: "d0"
				);

				#define one_0(x) asm volatile ( \
					"moveq #0, %%d0 \n" \
					"move.b (%[tp])+, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"move.l (%[tab], %%d0.w), %%d0 \n" \
					"and.l %[pln1], %%d0 \n" \
					"add.l %[base], %%d0 \n" \
					"move.l %%d0, (%[pld]) \n" \
					: [tp] "+a" (tdptr) \
					: [pln1] "d" (plane1), [base] "d" (base), [pld] "a" (pld), [tab] "a" (cnv_8to32_nib_tab) \
					: "d0" \
				)
#else					
				code >>= 3;
				base = cnv_4to32_tab[code & 0xf];
				code >>= 4;
				plane1 = cnv_4to32_tab[code & 0xf];

				#define one_0(x) *pld = base + (plane1 & cnv_8to32_nib_tab[((u8*)tdptr)[x]]);
#endif					

				one_0(0); one_0(1); one_0(2); one_0(3); one_0(4); one_0(5); one_0(6); one_0(7); 
				
#ifndef USE_68K_ASM
				tdptr += 4;
#endif					
				break;
			}
			case 1: // "fast" 3 color 2bpp tile
			{
				set_vram_addr;
		
				u32 base, plane1, plane2;
#ifdef USE_68K_ASM
				asm volatile (
					"ror.w #1, %[cd] \n"
					"move.w %[cd], %%d0 \n"
					"and.w %[tc], %%d0 \n"
					"move.l (%[tab], %%d0.w), %[base] \n"
					"ror.w #4, %[cd] \n"
					"move.w %[cd], %%d0 \n"
					"and.w %[tc], %%d0 \n"
					"move.l (%[tab], %%d0.w), %[pln1] \n"
					"ror.w #4, %[cd] \n"
					"and.w %[tc], %[cd] \n"
					"move.l (%[tab], %[cd].w), %[pln2] \n"
					: [base] "=&d" (base), [pln1] "=&d" (plane1), [pln2] "=&d" (plane2), [cd] "+d" (code)
					: [tab] "a" (cnv_4to32_tab), [tc] "d" (tc)
					: "d0"
				);

				#define one_1(x) asm volatile ( \
					"moveq #0, %%d0 \n" \
					"moveq #0, %%d1 \n" \
					"move.b 8(%[tp]), %%d1 \n" \
					"move.b (%[tp])+, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"add.w %%d1, %%d1 \n" \
					"add.w %%d1, %%d1 \n" \
					"move.l (%[tab], %%d0.w), %%d0 \n" \
					"move.l (%[tab], %%d1.w), %%d1 \n" \
					"and.l %[pln1], %%d0 \n" \
					"and.l %[pln2], %%d1 \n" \
					"add.l %[base], %%d0 \n" \
					"add.l %%d1, %%d0 \n" \
					"move.l %%d0, (%[pld]) \n" \
					: [tp] "+a" (tdptr) \
					: [pln1] "d" (plane1), [pln2] "d" (plane2), \
						[base] "d" (base), [pld] "a" (pld), [tab] "a" (cnv_8to32_nib_tab) \
					: "d0", "d1" \
				)
#else					
				code >>= 3;
				base = cnv_4to32_tab[code & 0xf];
				code >>= 4;
				plane1 = cnv_4to32_tab[code & 0xf];
				code >>= 4;
				plane2 = cnv_4to32_tab[code & 0xf];

				u32 nt1, nt2;
				#define one_1(x) \
					nt1 = cnv_8to32_nib_tab[((u8*)tdptr)[x]]; \
					nt2 = cnv_8to32_nib_tab[((u8*)tdptr)[x + 8]]; \
					*pld = base + (plane1 & nt1) + (plane2 & nt2);
#endif					

				one_1(0); one_1(1); one_1(2); one_1(3); one_1(4); one_1(5); one_1(6); one_1(7); 

				tdptr += 4;
#ifndef USE_68K_ASM
				tdptr += 4;
#endif					
				break;
			}
			case 2: // "slow plus" 2bpp tile
			{
				set_vram_addr;
		
				u32 base, plane1, plane2, plane12;
#ifdef USE_68K_ASM
				#define get_idxs_23 asm volatile ( \
					"move.b (%[tp])+, %%d1 \n" \
					"rol.w #2, %%d1 \n" \
					"move.w %%d1, %%d0 \n" \
					"and.w %[tc], %%d0 \n" \
					"move.l (%[tab], %%d0.w), %[base] \n" \
					"ror.w #4, %%d1 \n" \
					"and.w %[tc], %%d1 \n" \
					"move.l (%[tab], %%d1.w), %[pln1] \n" \
					"move.b (%[tp])+, %%d1 \n" \
					"rol.w #2, %%d1 \n" \
					"move.w %%d1, %%d0 \n" \
					"and.w %[tc], %%d0 \n" \
					"move.l (%[tab], %%d0.w), %[pln2] \n" \
					"ror.w #4, %%d1 \n" \
					"and.w %[tc], %%d1 \n" \
					"move.l (%[tab], %%d1.w), %[pln12] \n" \
					: [base] "=&d" (base), [pln1] "=&d" (plane1), [pln2] "=&d" (plane2), \
						[pln12] "=&d" (plane12), [tp] "+a" (tcptr) \
					: [tab] "a" (cnv_4to32_tab), [tc] "d" (tc) \
					: "d0", "d1" \
				)

				#define one_2(x) asm volatile ( \
					"moveq #0, %%d0 \n" \
					"moveq #0, %%d1 \n" \
					"move.b 8(%[tp]), %%d1 \n" \
					"move.b (%[tp])+, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"add.w %%d1, %%d1 \n" \
					"add.w %%d1, %%d1 \n" \
					"move.l (%[tab], %%d0.w), %%d0 \n" \
					"move.l (%[tab], %%d1.w), %%d1 \n" \
					"move.l %%d0, %%d2 \n" \
					"and.l %%d1, %%d2 \n" \
					"and.l %[pln1], %%d0 \n" \
					"and.l %[pln2], %%d1 \n" \
					"and.l %[pln12], %%d2 \n" \
					"add.l %[base], %%d0 \n" \
					"add.l %%d1, %%d0 \n" \
					"add.l %%d2, %%d0 \n" \
					"move.l %%d0, (%[pld]) \n" \
					: [tp] "+a" (tdptr) \
					: [pln1] "d" (plane1), [pln2] "d" (plane2), [pln12] "d" (plane12), \
						[base] "d" (base), [pld] "a" (pld), [tab] "a" (cnv_8to32_nib_tab) \
					: "d0", "d1", "d2" \
				)

				#define one_3(x) asm volatile ( \
					"moveq #0, %%d0 \n" \
					"moveq #0, %%d1 \n" \
					"move.b 8(%[tp]), %%d1 \n" \
					"move.b (%[tp])+, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"add.w %%d0, %%d0 \n" \
					"add.w %%d1, %%d1 \n" \
					"add.w %%d1, %%d1 \n" \
					"move.l (%[tab], %%d0.w), %%d0 \n" \
					"move.l (%[tab], %%d1.w), %%d1 \n" \
					"move.l %%d0, %%d2 \n" \
					"and.l %%d1, %%d2 \n" \
					"and.l %[pln1], %%d0 \n" \
					"and.l %[pln2], %%d1 \n" \
					"and.l %[pln12], %%d2 \n" \
					"add.l %[base], %%d0 \n" \
					"add.l %%d1, %%d0 \n" \
					"sub.l %%d2, %%d0 \n" /* only line that differs with one_2 */ \
					"move.l %%d0, (%[pld]) \n" \
					: [tp] "+a" (tdptr) \
					: [pln1] "d" (plane1), [pln2] "d" (plane2), [pln12] "d" (plane12), \
						[base] "d" (base), [pld] "a" (pld), [tab] "a" (cnv_8to32_nib_tab) \
					: "d0", "d1", "d2" \
				)
#else					
				#define get_idxs_23 \
					u32 nt1, nt2; \
					u8 v = ((u8*)tcptr)[0]; \
					base = cnv_4to32_tab[v & 0xf]; \
					plane1 = cnv_4to32_tab[v >> 4]; \
					v = ((u8*)tcptr)[1]; \
					plane2 = cnv_4to32_tab[v & 0xf]; \
					plane12 = cnv_4to32_tab[v >> 4]; \
					tcptr++;

				#define one_2(x) \
					nt1 = cnv_8to32_nib_tab[((u8*)tdptr)[x]]; \
					nt2 = cnv_8to32_nib_tab[((u8*)tdptr)[x + 8]]; \
					*pld = base + (plane1 & nt1) + (plane2 & nt2) + (plane12 & nt1 & nt2);				

				#define one_3(x) \
					nt1 = cnv_8to32_nib_tab[((u8*)tdptr)[x]]; \
					nt2 = cnv_8to32_nib_tab[((u8*)tdptr)[x + 8]]; \
					*pld = base + (plane1 & nt1) + (plane2 & nt2) - (plane12 & nt1 & nt2);				
#endif					
				get_idxs_23;
				
				one_2(0); one_2(1); one_2(2); one_2(3); one_2(4); one_2(5); one_2(6); one_2(7); 

				tdptr += 4;
#ifndef USE_68K_ASM
				tdptr += 4;
#endif					
				break;
			}
			case 3: // "slow minus" 2bpp tile
			{
				set_vram_addr;
		
				u32 base, plane1, plane2, plane12;

				get_idxs_23;

				one_3(0); one_3(1); one_3(2); one_3(3); one_3(4); one_3(5); one_3(6); one_3(7); 

				tdptr += 4;
#ifndef USE_68K_ASM
				tdptr += 4;
#endif					
				break;
			}
			case 4: // 4bpp tile
			{
				set_vram_addr;
		
				#define one_4(x) *pld = ((u32 *)tdptr)[x];
				one_4(0); one_4(1); one_4(2); one_4(3); one_4(4); one_4(5); one_4(6); one_4(7); 

				tdptr += 16;
				break;
			}
#ifdef USE_RECYCLED_TILES			
			case 5: // recycled tile, 16bits indicator
			{
				#define one_56r(x) tile_p[x] = ((u32 *)plc)[-1];
				#define one_56w(x) *pld = tile_p[x];

				u16 tile[TILE_SIZE / 2];
				u32 *tile_p = (u32 *) tile;
				u16 ind;
#ifdef USE_68K_ASM
				asm volatile ("move.w (%[tc])+, %[ind] \n" : [tc] "+a" (tcptr), [ind] "=d" (ind));
				#define one_5(x) asm volatile ( \
						"add.w %[ind], %[ind] \n" \
						"bcc.s 1f \n" \
						"move.w (%[td])+, %[tl] \n" \
						"1: \n" \
						: [td] "+a" (tdptr) : [ind] "d" (ind), [tl] "U" (tile[x]) : "memory")
				#define prep_56 \
					asm volatile( \
						"lsr.w #1, %[cd] \n" \
						"andi.w #0x1ffc, %[cd] \n" \
						"move.l (%[tab], %[cd].w), %[cd] \n" \
						"bclr #0x1e, %[cd] \n" \
						"move.l %[cd], (%[plc]) \n" \
						: [cd] "+d" (code) \
						: [tab] "a" (cnv_ti_to_reg_tab), [plc] "a" (plc))
#else
				ind = *tcptr++;
				#define one_5(x) if (ind & (1 << (15 - x))) tile[x] = *tdptr++
				#define prep_56 *plc = cnv_ti_to_reg_tab[code >> 3] & ~(0x4000 << 16);
#endif
				
				prep_56;
				
				one_56r(0); one_5(0);
				one_56r(1); one_5(1);
				one_56r(2); one_5(2);
				one_56r(3); one_5(3);
				one_56r(4); one_5(4);
				one_56r(5); one_5(5);
				one_56r(6); one_5(6);
				one_56r(7); one_5(7);

				set_vram_addr;

				one_5(8);  one_56w(0);
				one_5(9);  one_56w(1);
				one_5(10); one_56w(2);
				one_5(11); one_56w(3);
				one_5(12); one_56w(4);
				one_5(13); one_56w(5);
				one_5(14); one_56w(6);
				one_5(15); one_56w(7);

				break;
			}
			case 6: // recycled tile, 32bits indicator
			{
				u8 tile[TILE_SIZE];
				u32 *tile_p = (u32 *) tile;
				u32 inda, indb;
#ifdef USE_68K_ASM
				asm volatile ("move.w (%[tc])+, %[ind] \n" : [tc] "+a" (tcptr), [ind] "=d" (inda));
				asm volatile ("move.w (%[tc])+, %[ind] \n" : [tc] "+a" (tcptr), [ind] "=d" (indb));
				#define one_6a(x) asm volatile ( \
						"add.w %[ind], %[ind] \n" \
						"bcc.s 1f \n" \
						"move.b (%[td])+, %[tl] \n" \
						"1: \n" \
						: [td] "+a" (tdptr) : [ind] "d" (inda), [tl] "U" (tile[x]) : "memory")
				#define one_6b(x) asm volatile ( \
						"add.w %[ind], %[ind] \n" \
						"bcc.s 1f \n" \
						"move.b (%[td])+, %[tl] \n" \
						"1: \n" \
						: [td] "+a" (tdptr) : [ind] "d" (indb), [tl] "U" (tile[x]) : "memory")
#else
				inda = *tcptr++;
				indb = *tcptr++;
				u8 *tdptr_b = (u8 *) tdptr;
				#define one_6a(x) if (inda & (1 << (15 - x))) tile[x] = *tdptr_b++
				#define one_6b(x) if (indb & (1 << (31 - x))) tile[x] = *tdptr_b++
#endif
				
				prep_56;

				one_56r(0); one_6a(0);  one_6a(1);   
				one_56r(1); one_6a(2);  one_6a(3);   
				one_56r(2); one_6a(4);  one_6a(5);   
				one_56r(3); one_6a(6);  one_6a(7); 
				one_56r(4); one_6a(8);  one_6a(9); 
				one_56r(5); one_6a(10); one_6a(11); 
				one_56r(6); one_6a(12); one_6a(13); 
				one_56r(7); one_6a(14); one_6a(15); 
				
				set_vram_addr;

				one_6b(16); one_6b(17); one_56w(0);
				one_6b(18); one_6b(19); one_56w(1);
				one_6b(20); one_6b(21); one_56w(2);
				one_6b(22); one_6b(23); one_56w(3);
				one_6b(24); one_6b(25); one_56w(4);
				one_6b(26); one_6b(27); one_56w(5);
				one_6b(28); one_6b(29); one_56w(6);
				one_6b(30); one_6b(31); one_56w(7);
				
#ifndef USE_68K_ASM
				tdptr = (u16 *) tdptr_b;
#endif				
				break;
			}
#endif			
			case 7: // terminator
			{
				tilecodes_ptr = tcptr;
				tiledata_ptr = tdptr;
				return;
			}
		}
	}
}

inline __attribute__ ((always_inline))
static void unpackChunk(void)
{
#if !defined(USE_LZ4W) && !defined(USE_NO_LZ)
	static u16 * prev_dest_end = NULL;
#endif
//	KLog("bef_decode");
	//KDebug_StartTimer();
	
#if defined(USE_NO_LZ)
	u16 pack_size = *(u16*)chunk_ptr;
	chunk_ptr += 2;
	chunk_buffer_ptr[0] = (u16*)chunk_ptr;
	chunk_buffer_ptr[1] = (u16*)chunk_ptr;
#elif defined(USE_LZ4W)
	u16 pack_size = *(u16*)chunk_ptr;
	chunk_ptr += 2;
	lz4w_unpack_rts(chunk_ptr, (u8 *) chunk_buffer_ptr[chunk_buffer_idx_w]);
#else
	chunk_ptr -= 7; // the decoder will try to skip a 7 bytes header

	u32 res = lz4_decode(chunk_ptr, (u8 *) chunk_buffer_ptr[chunk_buffer_idx_w], (u8 *) prev_dest_end);
	u16 pack_size = res;
	u16 unpack_size = res >> 16;
#endif

	chunk_ptr += pack_size;

#if !defined(USE_LZ4W) && !defined(USE_NO_LZ)
	prev_dest_end = (u16 *)((u8 *) chunk_buffer_ptr[chunk_buffer_idx_w] + unpack_size);
#endif
#ifndef USE_NO_LZ
	chunk_buffer_idx_w = 1 - chunk_buffer_idx_w;
#endif				

	//KDebug_StopTimer();
//	KLog_U2("aft_decode ps ", pack_size, " us ", unpack_size);
}

__attribute__ ((noinline))
static void RTS_hInt_vblCtr(void)
{
#ifdef USE_RSC_AUDIO
	RSC_UpdateBlockIndex();
#else
	cur_vblank_idx++;
#endif
}

__attribute__ ((noinline))
static void RTS_hInt(void)
{
	static u16 *pal_ptr = NULL;
	static u16 pal_len = 0;
	
#ifdef USE_RSC_AUDIO
	RSC_UpdateBlockIndex();
#else
	cur_vblank_idx++;
#endif
	
	if (!chunk_frames_left && chunk_frames_pending)
	{
		frame_ptr = chunk_buffer_ptr[1 - chunk_buffer_idx_w];

		tilecodes_ptr = tiledata_ptr = frame_ptr;

		chunk_frames_left = *frame_ptr++;
		chunk_frames_pending = FALSE;

		tilecodes_ptr = (u16 *) ((u8 *) tilecodes_ptr + *frame_ptr++);
		tiledata_ptr = (u16 *) ((u8 *) tiledata_ptr + *frame_ptr++);
	}

#ifdef USE_RSC_AUDIO
	if (frame_time_rsc[cur_frame] >= (RSC_GetCurrentBlockIndex() - start_time))
#else	
	if (cur_vblank_idx - prev_vblank_idx < FRAME_VBL_COUNT)
#endif		
	{
		return;
	}

#ifndef USE_RSC_AUDIO
	prev_vblank_idx = cur_vblank_idx;
#endif
	
	// enable nested h-interrupts to properly count vblanks
	SYS_setInterruptMaskLevel(2);
	internalHIntCB = RTS_hInt_vblCtr;
	
	if (chunk_frames_left)
	{
		//KDebug_StartTimer();

		// upload tilemap & palette (1 frame lag)
#if defined(USE_RSC_AUDIO) || defined(USE_RSC_LOCKS)
		RSC_Set68kBusLockedFlag(TRUE);
#endif

		VDP_setEnable(FALSE);
		uploadTilemap();
		if (pal_len)
			VDP_setPaletteColors(0, pal_ptr, pal_len);
		VDP_setEnable(TRUE);

#if defined(USE_RSC_AUDIO) || defined(USE_RSC_LOCKS)
		RSC_Set68kBusLockedFlag(FALSE);
#endif

		// load frame palette (if there is one)
		pal_len = *frame_ptr++;
		if (pal_len)
		{
			pal_ptr = frame_ptr;
			frame_ptr += pal_len;
		}

		decodeTilemap();

#if defined(USE_RSC_AUDIO) || defined(USE_RSC_LOCKS)
		if (cur_frame < 200)
			RSC_Set68kBusLockedFlag(TRUE);
#endif

		decodeTiles();
		
#if defined(USE_RSC_AUDIO) || defined(USE_RSC_LOCKS)
		if (cur_frame < 200)
			RSC_Set68kBusLockedFlag(FALSE);
#endif

		chunk_frames_left--;
		cur_frame++;

		//KDebug_StopTimer();
	}
	
	if (!frameCallback(cur_frame, frame_count) || cur_frame >= frame_count)
	{
#if defined(USE_RSC_AUDIO) || defined(USE_RSC_LOCKS)
		RSC_Set68kBusLockedFlag(TRUE);
#endif

		uploadTilemap();
		
		if (pal_len)
			VDP_setPaletteColors(0, pal_ptr, pal_len);

#if defined(USE_RSC_AUDIO) || defined(USE_RSC_LOCKS)
		RSC_Set68kBusLockedFlag(FALSE);
#endif
		
		continue_playing = FALSE;
	}

	internalHIntCB = RTS_hInt;
}

void RTS_init(const u8 * rts_anim)
{
	char magic[] = RTS_MAGIC_ID;
	u16 *rts_anim_w = (u16 *)rts_anim;

	if (rts_anim[0] != magic[0] || rts_anim[1] != magic[1] || rts_anim[2] != magic[2] || rts_anim[3] != magic[3])
		SYS_die("Not a RTS stream");

	stream_version = rts_anim[4];
	stream_flags = rts_anim[5];
	
	frame_width = rts_anim[6];
	frame_height = rts_anim[7];
	frame_size = frame_width * frame_height;
	
	frame_count = rts_anim_w[4];
	wram_buffer_size = rts_anim_w[6];
	
	frame_ptr = NULL;
	chunk_ptr = (u8 *) &rts_anim[16];
	cur_frame = 0;
#ifndef USE_RSC_AUDIO
	cur_vblank_idx = 0;
	prev_vblank_idx = 0;
#endif
	chunk_frames_left = 0;
	chunk_frames_pending = 0;
	chunk_buffer_idx_w = 0;
	frameCallback = dummyFrameCallback;
	
	tilemap_buffer = MEM_alloc((frame_size << 1) + frame_size);
	if (!tilemap_buffer)
		SYS_die("Could not allocate RTS tilemap buffer");
	memsetU16(tilemap_buffer, 0, frame_size);
	u32 from = (u32)tilemap_buffer >> 1;
	tilemap_from[0] = 0x9500 + (from & 0xff);
	from >>= 8;
	tilemap_from[1] = 0x9600 + (from & 0xff);
	from >>= 8;
	tilemap_from[2] = 0x9700 + (from & 0x7f);
		
	tileidxs_buffer = MEM_alloc(frame_size << 2);
	if (!tileidxs_buffer)
		SYS_die("Could not allocate RTS tileidxs buffer");
	memsetU32(tileidxs_buffer, 0, frame_size);

	tilemap_lut =  MEM_alloc(frame_height << 2);
	if (!tilemap_lut)
		SYS_die("Could not allocate RTS tilemap LUT");
	
	u16 pw = planWidth << 1;

	DMA_doVRamFill(SYSTILES_Y_OFF / 8 * pw, SCREEN_HEIGHT * pw, 0, 1);

	u16 to = (SYSTILES_Y_OFF / 8 + ((SCREEN_HEIGHT / 8 - frame_height) >> 1)) * pw;
	to += SCREEN_WIDTH / 8 - frame_width;
	for (u16 y = 0; y < frame_height; ++y)
	{
		tilemap_lut[y] = GFX_DMA_VRAM_ADDR(to);
		to += pw;
	}

	DMA_waitCompletion();

#ifndef USE_NO_LZ
	chunk_buffer = MEM_alloc(wram_buffer_size);
	if (!chunk_buffer)
		SYS_die("Could not allocate RTS chunk buffer");
	chunk_buffer_ptr[0] = chunk_buffer;
	chunk_buffer_ptr[1] = chunk_buffer + (wram_buffer_size >> 2);
#else
	chunk_buffer = NULL;
	chunk_buffer_ptr[0] = NULL;
	chunk_buffer_ptr[1] = NULL;
#endif
	
	aAddrSave = VDP_getAPlanAddress();
	bAddrSave = VDP_getBPlanAddress();
	sAddrSave = VDP_getSpriteListAddress();
	hAddrSave = VDP_getHScrollTableAddress();

	VDP_setAutoInc(2);
	VDP_setPlanSize(64, 32);
	VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
	maps_addr = 0x0000; // prevent SGDK from loading font
	VDP_setBPlanAddress(0x0000);
	VDP_setAPlanAddress(0x0000);
	VDP_setHScrollTableAddress(0x0000);
	VDP_setSpriteListAddress(0x0000);
	
	VDP_setVerticalScroll(PLAN_A, SYSTILES_Y_OFF);
	VDP_setVerticalScroll(PLAN_B, SYSTILES_Y_OFF);
	
	
	hIntSave = internalHIntCB;
	internalHIntCB = RTS_hInt;
	VDP_setHIntCounter(((SCREEN_HEIGHT / 8 - frame_height) << 2) + (frame_height << 3) - 1);

	unpackChunk();
	unpackChunk();

	KLog_U1("f ", MEM_getFree());
}

void RTS_close(void)
{
	VDP_setHInterrupt(FALSE);
	internalHIntCB = hIntSave;
	
#ifdef USE_RSC_AUDIO
	VDP_setReg(1, VDP_getReg(1) | 0x20);
#endif	

	VDP_waitVSync();
	VDP_setPalette(PAL0, palette_black);
	VDP_setPalette(PAL1, palette_black);
	
	VDP_setAPlanAddress(aAddrSave);
	VDP_setHScrollTableAddress(hAddrSave);
	VDP_setBPlanAddress(bAddrSave);
	VDP_setSpriteListAddress(sAddrSave);

#ifndef USE_NO_LZ
	MEM_free(chunk_buffer);
#endif	
	MEM_free(tilemap_lut);
	MEM_free(tileidxs_buffer);
	MEM_free(tilemap_buffer);
}

void RTS_getFrameDimensions(u16 * width, u16 * height, u16 * frm_count, u16 * vbl_count)
{
	if (width) *width = frame_width << 3;
	if (height) *height = frame_height << 3;
	if (frm_count) *frm_count = frame_count;
	if (vbl_count) *vbl_count = FRAME_VBL_COUNT;
}

void RTS_setFrameCallback(frameCallback_t cb)
{
	frameCallback = cb;
}

void RTS_playAnim(void)
{
	u16 chunk_idx = 0;
	u8 ending = FALSE;
	continue_playing = TRUE;
	
	start_time = RSC_GetCurrentBlockIndex();
#ifdef USE_RSC_AUDIO
	VDP_setReg(1, VDP_getReg(1) & ~0x20);
#endif	
	VDP_setHInterrupt(TRUE);

	while(continue_playing)
	{
		if (!chunk_frames_pending && !ending)
		{
			if (chunk_idx >= 2)
				unpackChunk();
#ifndef USE_NO_LZ
			else
				chunk_buffer_idx_w = 1 - chunk_buffer_idx_w;
#endif				

			// a frame count of zero indicates end of animation
			ending = *chunk_buffer_ptr[chunk_buffer_idx_w] == 0;
			if (!ending)
			{
				chunk_frames_pending = TRUE;
			}

			chunk_idx++;
		}
	}
}
