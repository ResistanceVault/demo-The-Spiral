// MegaDrive 68k API for replaying RSE SoundChunks PCM streams with the Z80
// By GliGli

#pragma once

void RSC_Init(const u8 * rsc_track); // rsc_track aligned to 4096 bytes
void RSC_Close(void);
void RSC_Set68kBusLockedFlag(u8 flag);
u8 RSC_IsTrackFinished(void);
void RSC_StopTrack(u8 waitFinished);
s8 RSC_GetLastSample(void);
u32 RSC_GetCurrentBlockIndex(void); // incremented at 26390 / 8 / CHUNK_SIZE Hz
void RSC_UpdateBlockIndex(void);
void RSC_FlushQueue(void); // safe version regarding PCM playback
