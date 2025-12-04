#pragma once

#include <genesis.h>

#define FIRE_WIDTH 160
#define FIRE_HEIGHT 56

void firefx_init(VDPPlan plan, u8 palette);
void firefx_loop(void);