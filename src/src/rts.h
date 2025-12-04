// MegaDrive 68k API for replaying RSE TileSteam animations
// By GliGli

#pragma once

#include <genesis.h>

typedef u8 frameCallback_t(u16 cur_frame, u16 frame_count); // return TRUE to continue playback

void RTS_init(const u8 * rts_anim);
void RTS_getFrameDimensions(u16 * width, u16 * height, u16 * frm_count, u16 * vbl_count);
void RTS_setFrameCallback(frameCallback_t cb);
void RTS_playAnim(void);
void RTS_close(void);