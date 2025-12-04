#define HSCROLLS_X_OFFSET -4

#define HSCROLL_COUNT 64
#define SIGNOF(x) (((x) > 0) ? 1 : (((x) < 0) ? -1 : 0))

#define HSCROLLS_ADDR 2048

__attribute__((section(".text.hscrolls"), aligned(HSCROLLS_ADDR))) const u16 hscrolls[HSCROLL_COUNT][TERRAIN_FB_HEIGHT] =
{
#define DO_1_L_(i, j) ((j) * (i) * (i) * SIGNOF(i) / (TERRAIN_FB_HEIGHT * 2 * 8192) + HSCROLLS_X_OFFSET),
#define DO_1_L(i, j) DO_1_L_((i) * 16, ((j) - SCREEN_HEIGHT) * ((j) - SCREEN_HEIGHT) * 2 / TERRAIN_FB_HEIGHT)
	
#define DO_8_L(i, j) \
	DO_1_L(i, (j) * 8 + 0) \
	DO_1_L(i, (j) * 8 + 1) \
	DO_1_L(i, (j) * 8 + 2) \
	DO_1_L(i, (j) * 8 + 3) \
	DO_1_L(i, (j) * 8 + 4) \
	DO_1_L(i, (j) * 8 + 5) \
	DO_1_L(i, (j) * 8 + 6) \
	DO_1_L(i, (j) * 8 + 7)
	
#define DO_1_H(x) {  \
		DO_8_L(x, 0) DO_8_L(x, 1) DO_8_L(x, 2) DO_8_L(x, 3) DO_8_L(x, 4) DO_8_L(x, 5) DO_8_L(x, 6) DO_8_L(x, 7) \
		DO_8_L(x, 8) DO_8_L(x, 9) DO_8_L(x, 10) DO_8_L(x, 11) DO_8_L(x, 12) DO_8_L(x, 13) DO_8_L(x, 14) DO_8_L(x, 15) \
		DO_8_L(x, 16) DO_8_L(x, 17) \
	},
	
#define DO_8_H(x) \
	DO_1_H((x) + 0) DO_1_H((x) + 1) DO_1_H((x) + 2) DO_1_H((x) + 3) \
	DO_1_H((x) + 4) DO_1_H((x) + 5) DO_1_H((x) + 6) DO_1_H((x) + 7)

	DO_8_H(0) DO_8_H(8) DO_8_H(16) DO_8_H(24) DO_8_H(-32) DO_8_H(-24) DO_8_H(-16) DO_8_H(-8) 
};

static const u32 hscroll_regs[HSCROLL_COUNT] =
{
#define DO_REG(i) (HSCROLLS_ADDR + (i) * TERRAIN_FB_HEIGHT * sizeof(u16))
#define DO_REGS(i) (0x9500UL | ((DO_REG(i) >> 1) & 0xff)) | ((0x9600UL | ((DO_REG(i) >> 9) & 0xff)) << 16),

#define DO_8_REGS(x) \
	DO_REGS((x) + 0) DO_REGS((x) + 1) DO_REGS((x) + 2) DO_REGS((x) + 3) \
	DO_REGS((x) + 4) DO_REGS((x) + 5) DO_REGS((x) + 6) DO_REGS((x) + 7)

	DO_8_REGS(0) DO_8_REGS(8) DO_8_REGS(16) DO_8_REGS(24) DO_8_REGS(32) DO_8_REGS(40) DO_8_REGS(48) DO_8_REGS(56) 
};