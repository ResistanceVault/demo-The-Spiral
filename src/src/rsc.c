#include <genesis.h>

#include "rsc.h"
#include "z80_rsc.h"
#include "transition_helper.h"

#define Z80_RSCPARAMS 0xff0

#define Z80_RSCFLAGS (Z80_RSCPARAMS + 0x00)
#define Z80_RSCBANK (Z80_RSCPARAMS + 0x01)
#define Z80_68KLOCKED (Z80_RSCPARAMS + 0x02)
#define Z80_LASTSAMPLE (Z80_RSCPARAMS + 0x03)
#define Z80_BLOCKCOUNTER (Z80_RSCPARAMS + 0x04)
#define Z80_RSCBANKSTART (Z80_RSCPARAMS + 0x08)

extern void RSE_raw_vInt(void);

static vu16 intLevelSave;

static vu32 blockIndex;

inline static void disableInts(void)
{
//        intLevelSave = SYS_getAndSetInterruptMaskLevel(7);
}

inline static void enableInts(void)
{
//        SYS_setInterruptMaskLevel(intLevelSave);
}

inline static void fastRequestZ80Bus(void)
{
	register vu16 *pw_bus asm ("d0") = (vu16 *) Z80_HALT_PORT;

	// take bus and end reset
	*pw_bus = 0x0100;

	// wait for bus taken
	while (*pw_bus & 0x0100)
		asm volatile ("nop\nnop\nnop\nnop\n");
}

inline static void internalSet68kBusLockedFlag(u8 flag)
{
	fastRequestZ80Bus();
	Z80_write(Z80_68KLOCKED, flag);
	Z80_releaseBus();
}

static void RSC_vInt(void)
{
	RSE_raw_vInt();
	RSC_UpdateBlockIndex();
}

void RSC_Init(const u8 * rsc_track)
{
	u8 sts;
	
	blockIndex = 0;
	
	disableInts();

	Z80_loadCustomDriver(z80_rsc, sizeof(z80_rsc));

	fastRequestZ80Bus();
	
	// config
	Z80_write(Z80_RSCBANK, (u32)rsc_track >> 15);
	Z80_write(Z80_RSCBANKSTART, ((u32)rsc_track >> 8) | 0x80);
	
	// 68k side init done
	Z80_write(Z80_RSCFLAGS, 0x01);
	Z80_releaseBus();

	// wait Z80 side init done
	do
	{
		waitSubTick(SUBTICKPERSECOND / 100);
		fastRequestZ80Bus();
		sts = Z80_read(Z80_RSCFLAGS);
		Z80_releaseBus();
	}
	while(!(sts & 2));
	
	// install int handler to Set68kBusLockedFlag while 68k vInt is executing
	internalVIntCB = RSC_vInt;

	enableInts();
}

void RSC_Close(void)
{
	Z80_loadDriver(Z80_DRIVER_NULL, TRUE);
}

u8 RSC_IsTrackFinished(void)
{
	disableInts();
	fastRequestZ80Bus();
	u8 sts = Z80_read(Z80_RSCFLAGS);
	Z80_releaseBus();
	enableInts();
	
	return !!(sts & 4);
}

inline __attribute__((always_inline))
void RSC_Set68kBusLockedFlag(u8 flag)
{
	disableInts();
	if (flag)
	{
		internalSet68kBusLockedFlag(0x80);
	}
	else
	{
		internalSet68kBusLockedFlag(0x00);
	}
	enableInts();
}

void RSC_StopTrack(u8 waitFinished)
{
	// send stop request to Z80
	disableInts();
	fastRequestZ80Bus();
	Z80_write(Z80_RSCFLAGS, Z80_read(Z80_RSCFLAGS) | 8);
	Z80_releaseBus();
	enableInts();

	if (waitFinished)
	{
		do
		{
			waitSubTick(SUBTICKPERSECOND / 100);
		}
		while(!RSC_IsTrackFinished());
	}
}

inline __attribute__((always_inline))
s8 RSC_GetLastSample(void)
{
	disableInts();
	fastRequestZ80Bus();
	s16 ls = Z80_read(Z80_LASTSAMPLE);
	Z80_releaseBus();
	enableInts();

	return ls - 128;
}

inline __attribute__((always_inline))
u32 RSC_GetCurrentBlockIndex(void)
{
	return blockIndex;
}

inline __attribute__((always_inline))
void RSC_UpdateBlockIndex(void)
{
	// handle blockIndex
	fastRequestZ80Bus();
	u8 zbc = Z80_read(Z80_BLOCKCOUNTER);
	Z80_releaseBus();

	static u8 prev_zbc = 0;
	if (zbc > prev_zbc)
	{
		blockIndex += (zbc - prev_zbc);
		prev_zbc = zbc;
	}
	else if (zbc < prev_zbc)
	{
		blockIndex += (zbc + 256 - prev_zbc);
		prev_zbc = zbc;
	}
}

inline __attribute__((always_inline))
void RSC_FlushQueue(void)
{
	RSC_Set68kBusLockedFlag(TRUE);
	DMA_flushQueue();
	RSC_Set68kBusLockedFlag(FALSE);
}