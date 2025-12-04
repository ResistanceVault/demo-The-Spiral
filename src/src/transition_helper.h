#pragma once

#include <genesis.h>
#include <kdebug.h>
#include "easing_table.h"
#include "../src/rsc.h"

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 224

#define SCREEN_TILE_WIDTH (SCREEN_WIDTH / 8)
#define SCREEN_TILE_HEIGHT (SCREEN_HEIGHT / 8)

#define TILE_PXLEN 64

#define COL_REDSFT           0
#define COL_GREENSFT         4
#define COL_BLUESFT          8

#define COL_REDMASK          0x000F
#define COL_GREENMASK        0x00F0
#define COL_BLUEMASK         0x0F00

#define ALIGNED(aln) __attribute__((aligned((aln))))
#define ALIGN_PTR(ptr, shift) ((void *) (((u32) (ptr) + ((1 << (shift)) - 1)) & ~((1 << (shift)) - 1)))

#define ZERO_TABLE_LEN 256
extern const u16 zero_table[];

extern u16 vramIndex;
extern u8 spriteIndex;

extern const u16 framerate_adapter[2048];
extern const u16 framerate_adapter_inv[2048];
extern const u8 framerate_adapter_inc[2048];

#define NOINLINE __attribute__((noinline))
#define ALWAYS_INLINE inline __attribute__((always_inline))

// /!\ for those macros, always do eg. 42 * FRAME_LEN to ensure proper rounding (not eg. FRAME_LEN * 42)

#define FRAMES_PER_BEAT_RAW 28 // 128.57BPM
#define KICK_LEN 98523 / 96 // 128.57BPM

#ifdef FIFTY
	#define FRAME_LEN 26390 / (50 * 48) // 26390 Hz PCM
	#define FRAME_LEN_INV (50 * 48) / 26390 // 26390 Hz PCM
	#define FRAMES_PER_BEAT FRAMES_PER_BEAT_RAW * 50 / 60
#else
	#define FRAME_LEN 26390 / (60 * 48) // 26390 Hz PCM
	#define FRAME_LEN_INV (60 * 48) / 26390 // 26390 Hz PCM
	#define FRAMES_PER_BEAT FRAMES_PER_BEAT_RAW
#endif

#define RSE_ALLOC_BUFFER_SIZE (16 * 1024)

// optimized versions (fully signed)
#undef fix16Div
#undef fix16Mul
#define fix16Div(val1, val2) ((((s16) (val1) << FIX16_FRAC_BITS)) / ((s16) (val2)))
#define fix16Mul(val1, val2) ((((s16) (val1)) * ((s16) (val2))) >> FIX16_FRAC_BITS)

void RSE_pause(u16 frames);
void RSE_resetScrolling(void);
void RSE_clearAll(void);
void RSE_reuploadSystemTiles(void);
u16 RSE_colMul(u16 A, u16 B);
u16 RSE_colAdd(u16 A, u16 B);
u16 RSE_colSub(u16 A, u16 B);
u16 RSE_colDivInt(u16 A, u16 B);
u16 RSE_colLerp(u16 A, u16 B, u16 i);

void RSE_Safe_SPR_setFrame(Sprite *sprite, s16 frame);

void RSE_colorToHSL(u16 color, fix16 *hue, fix16 *sat, fix16 *lit);
u16 RSE_HSLToColor(fix16 hue, fix16 sat, fix16 lit);

void RSE_logFPS(void);

void RSE_setVIntCallback(_voidCallback cb);
s16 RSE_isVIntCallbackUsed(void);
void RSE_init(void);
void RSE_nullSub(void);

void RSE_initEasedFading(const u16 *palsrc, const u16 *paldst, u16 numcol);
void RSE_initHSLEasedFadein(const u16 *palsrc, fix16 hue, fix16 sat, fix16 lit, u16 numcol);
void RSE_initHSLEasedFadeout(const u16 *palsrc, fix16 hue, fix16 sat, fix16 lit, u16 numcol);
u16 RSE_updateEasedFading(u16 shift, s16 inc);
void RSE_buildEasedFadingTable(u16 *output, u16 shift, s16 inc, u16 numframes);
u16 *RSE_getEasedPalette(void);

void RSE_setPalette(u16 pal, const u16 *data);

void RSE_initAlloc(u16 size);
void * RSE_alloc(u16 size);
void RSE_resetAlloc(void);

#define RSE_SPRITE_FLAG_BACKWARD_LINK 1

u16 RSE_loadSprite(const SpriteDefinition *spriteDef, u8 startSprite, s16 x, s16 y, u16 attribut, u8 flags);
