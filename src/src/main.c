#include "genesis.h"
#include "transition_helper.h"
#include "fb.h"
#include "../res/vgm.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

/* 
Resistance 2019

Code : GliGli
Music : AceMan
Gfx : Grass, GliGli, Optic, Fra
Framework : Stef
*/

u16 vramIndex;
u8 spriteIndex;

typedef struct
{
	u32 time;
	const void * data; // effectCallback_t
	u16 flags;
} screen_t;

typedef void effectCallback_t(u32 start, u32 end);

#define SF_NO_CLEAR_ALL 1
#define SF_NO_WAIT_END 2
#define SF_NO_RESET_ALLOC 4

void precalc_screen(u32 start, u32 end);
void galaxy_screen(u32 start, u32 end);
void ending_screen(u32 start, u32 end);
void stars_screen(u32 start, u32 end);
void earth_screen(u32 start, u32 end);
void terrain_screen(u32 start, u32 end);
void cave_screen(u32 start, u32 end);
void bump_screen(u32 start, u32 end);
void fluidsim_screen(u32 start, u32 end);
void scroller_screen(u32 start, u32 end);
void seaside_screen(u32 start, u32 end);
void flyby_screen(u32 start, u32 end);

const screen_t screens_table[] =
{
	{ 0 * KICK_LEN,	precalc_screen,		SF_NO_WAIT_END},

	{18 * KICK_LEN,	galaxy_screen,		SF_NO_WAIT_END | SF_NO_RESET_ALLOC},
	{ 8 * KICK_LEN,	stars_screen,		SF_NO_WAIT_END},
	{ 8 * KICK_LEN,	earth_screen,		SF_NO_WAIT_END},
	{ 8 * KICK_LEN,	terrain_screen,		SF_NO_WAIT_END},
	{ 4 * KICK_LEN,	cave_screen,		0},

	{12 * KICK_LEN,	bump_screen,		SF_NO_WAIT_END | SF_NO_RESET_ALLOC},
	{ 8 * KICK_LEN,	flyby_screen,		SF_NO_WAIT_END},
	{12 * KICK_LEN,	fluidsim_screen,	SF_NO_WAIT_END},
	{10 * KICK_LEN,	scroller_screen,	SF_NO_WAIT_END},
	{18 * KICK_LEN,	seaside_screen,		0},

	{ 8 * KICK_LEN,	ending_screen,		0},
};

#define RSE_SCREENS_COUNT (sizeof(screens_table) / sizeof(screen_t))

int main()
{
	u32 last_time;
	u32 next_time;
	u8 screen_index = 0;

	RSE_init();
	
	last_time = 0;
	for(;;)
	{
		const screen_t *cur_screen = &screens_table[screen_index];
		
		next_time = last_time + cur_screen->time;
		
		if(!(cur_screen->flags & SF_NO_RESET_ALLOC))
			RSE_resetAlloc();
		
		if(!(cur_screen->flags & SF_NO_CLEAR_ALL))
			RSE_clearAll();
		
		if (screen_index == 1)
		{
			RSC_Init(rsc_fon);
		}
		
		if (cur_screen->data)
		{
			effectCallback_t *effect = (effectCallback_t *) cur_screen->data;
			
			effect(last_time, next_time);
		}

		if(!(cur_screen->flags & SF_NO_WAIT_END))
			while(RSC_GetCurrentBlockIndex() < next_time)
				VDP_waitVSync();

		last_time = next_time;

		screen_index++;
		if (screen_index >= RSE_SCREENS_COUNT)
			screen_index = 0;
	}
}

// stubs for leaner SGDK

__attribute__((weak))
TileSet** uploads;   

__attribute__((weak))
u16 BMP_doHBlankProcess(void)
{
	return 0;
}

__attribute__((weak))
void BMP_doVBlankProcess(void)
{
	// nothing
}

__attribute__((weak))
void JOY_init(void)
{
	// nothing
}

__attribute__((weak))
void JOY_update(void)
{
	// nothing
}

__attribute__((weak))
u32 lz4w_unpack(const u8 *src, u8 *dest)
{
	return 0;
}

__attribute__((weak))
u32 aplib_unpack(u8 *src, u8 *dest)
{
	return 0;
}

__attribute__((weak))
u16 SND_getForceDelayDMA_XGM(void)
{
	return 0;
}

__attribute__((weak))
void XGM_doVBlankProcess(void)
{
	// nothing
}

__attribute__((weak))
void XGM_set68KBUSProtection(u8 value)
{
	// nothing
}

__attribute__((weak))
void TC_doVBlankProcess(void)
{
	// nothing
}
