/*
 * The machine as the game code sees it: 68000 registers, 64K of work RAM,
 * the cartridge ROM and the memory-mapped hardware.
 *
 * The translated game code keeps the original's view of memory. RAM is one
 * big-endian byte image laid out exactly like the Mega Drive's, and address
 * registers hold real 68000 addresses. That is what lets the port's RAM be
 * compared byte for byte, frame by frame, with the original game's.
 */
#ifndef S2C_MEM_H
#define S2C_MEM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

#define ROM_SIZE 0x100000u

/* ---- 68000 registers --------------------------------------------------- */

struct M68K {
	u32 d[8];
	u32 a[7];
};
extern struct M68K cpu;

#define d0 cpu.d[0]
#define d1 cpu.d[1]
#define d2 cpu.d[2]
#define d3 cpu.d[3]
#define d4 cpu.d[4]
#define d5 cpu.d[5]
#define d6 cpu.d[6]
#define d7 cpu.d[7]
#define a0 cpu.a[0]
#define a1 cpu.a[1]
#define a2 cpu.a[2]
#define a3 cpu.a[3]
#define a4 cpu.a[4]
#define a5 cpu.a[5]
#define a6 cpu.a[6]

/* Low byte / low word of a register, and writes that leave the rest alone
 * (what move.b / move.w to a data register do). */
#define B(r) ((u8)(r))
#define W(r) ((u16)(r))
#define SETB(r, v) ((r) = ((r) & 0xFFFFFF00u) | (u8)(v))
#define SETW(r, v) ((r) = ((r) & 0xFFFF0000u) | (u16)(v))

/* Sign extensions: ext.w, and what movea.w / adda.w do to their operand. */
#define EXT8(v) ((u16)(s16)(s8)(v))
#define EXT16(v) ((u32)(s32)(s16)(v))

/* dbf: decrement the low word; the loop continues until it reaches -1. */
static inline bool dbf(u32 *reg)
{
	u16 count = (u16)(*reg - 1);
	*reg = (*reg & 0xFFFF0000u) | count;
	return count != 0xFFFF;
}

/* lsl.w / lsr.w with the count in a register (the 68000 uses count mod 64). */
static inline u16 lsl_w(u16 value, u32 count)
{
	count &= 63;
	return count >= 16 ? 0 : (u16)(value << count);
}

static inline u16 lsr_w(u16 value, u32 count)
{
	count &= 63;
	return count >= 16 ? 0 : (u16)(value >> count);
}

/* ---- memory ------------------------------------------------------------ */

extern u8 ram[0x10000];   /* 68000 work RAM, $FF0000-$FFFFFF, big-endian */
extern u8 rom[ROM_SIZE];  /* cartridge ROM */
extern u8 z80ram[0x2000]; /* Z80 RAM, $A00000-$A01FFF */

/* Controller state for ports 1 and 2, one bit per button, 1 = held:
 * bit 0 up, 1 down, 2 left, 3 right, 4 B, 5 C, 6 A, 7 Start. */
extern u8 pad_buttons[2];

/* $A10001: bit 7 = overseas console, bit 6 = PAL. */
extern u8 hw_version;

/* Slow path: ROM and memory-mapped hardware. */
u8 bus_r8(u32 addr);
u16 bus_r16(u32 addr);
void bus_w8(u32 addr, u8 value);
void bus_w16(u32 addr, u16 value);

static inline u8 r8(u32 addr)
{
	addr &= 0xFFFFFF;
	if (addr >= 0xE00000)
		return ram[addr & 0xFFFF];
	return bus_r8(addr);
}

static inline u16 r16(u32 addr)
{
	addr &= 0xFFFFFF;
	if (addr >= 0xE00000)
		return (u16)(ram[addr & 0xFFFF] << 8 | ram[(addr + 1) & 0xFFFF]);
	return bus_r16(addr);
}

static inline u32 r32(u32 addr)
{
	return (u32)r16(addr) << 16 | r16(addr + 2);
}

static inline void w8(u32 addr, u8 value)
{
	addr &= 0xFFFFFF;
	if (addr >= 0xE00000)
		ram[addr & 0xFFFF] = value;
	else
		bus_w8(addr, value);
}

static inline void w16(u32 addr, u16 value)
{
	addr &= 0xFFFFFF;
	if (addr >= 0xE00000) {
		ram[addr & 0xFFFF] = (u8)(value >> 8);
		ram[(addr + 1) & 0xFFFF] = (u8)value;
	} else {
		bus_w16(addr, value);
	}
}

/* A long write is two word writes, high word first. For the VDP ports this
 * is what makes `move.l #command,(VDP_control_port)` send both halves. */
static inline void w32(u32 addr, u32 value)
{
	w16(addr, (u16)(value >> 16));
	w16(addr + 2, (u16)value);
}

#endif
