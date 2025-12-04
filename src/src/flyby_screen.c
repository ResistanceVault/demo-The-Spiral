#include "genesis.h"
#include "transition_helper.h"
#include "rts.h"
#include "fb.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

void flyby_screen(u32 start, u32 end)
{
	MEM_init();

	RTS_init(rts_flyby);

#ifdef FIFTY
	#define OFF 26
#else		
	#define OFF 24
#endif

	u32 screen_start = start - OFF * FRAME_LEN;

	while(RSC_GetCurrentBlockIndex() < screen_start)
	{
		VDP_waitVSync();
	}

	RTS_playAnim();
	
	RTS_close();
	
	FB_MEM_init();
	RSE_initAlloc(RSE_ALLOC_BUFFER_SIZE);
}