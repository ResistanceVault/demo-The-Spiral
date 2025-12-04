#include "genesis.h"
#include "transition_helper.h"

#ifndef FIFTY
	#include "../res/gfx.h"
#else
	#include "../res/gfx_fifty.h"
#endif	

void ending_screen(u32 start, u32 end)
{
	RSC_Set68kBusLockedFlag(TRUE);
	VDP_setEnable(FALSE);

	vramIndex = TILE_USERINDEX;
	VDP_drawImageEx(PLAN_B, &galaxy, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, vramIndex), 0, 0, TRUE, DMA);
	vramIndex += galaxy.tileset->numTile;
	VDP_drawImageEx(PLAN_A, &credits, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, vramIndex), 0, 0, TRUE, DMA);
	vramIndex += credits.tileset->numTile;

	while (RSC_GetCurrentBlockIndex() < start);

	VDP_setVerticalScroll(PLAN_A, -SCREEN_HEIGHT);
	
	VDP_setEnable(TRUE);
	RSC_Set68kBusLockedFlag(FALSE);

	while (RSC_GetCurrentBlockIndex() < start + KICK_LEN)
		VDP_waitVSync();
	
	VDP_setVerticalScroll(PLAN_A, 0);
}
