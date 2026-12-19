/*
 * Address decoding for everything that is not work RAM: the ROM, the Z80's
 * RAM, the controller ports and the VDP ports.
 */
#include <stdio.h>

#include "mem.h"
#include "vdp.h"

struct M68K cpu;
u8 ram[0x10000];
u8 rom[ROM_SIZE];
u8 z80ram[0x2000];
u8 pad_buttons[2];
u8 hw_version = 0x80 | 0x20; /* overseas, NTSC, no expansion unit */

/* Controller ports: the TH line (bit 6 of the data port) selects which half
 * of the buttons a three-button pad puts on the other lines. */
static u8 pad_th[2] = { 0x40, 0x40 };

static void unmapped(const char *what, u32 addr)
{
	static int reports;
	if (reports < 20) {
		reports++;
		fprintf(stderr, "bus: unmapped %s at $%06X\n", what, addr);
	}
}

/* Buttons are active low on the wire. */
static u8 pad_read(int port)
{
	u8 released = (u8)~pad_buttons[port];
	if (pad_th[port])
		return 0x40 | (released & 0x3F);           /* C B Right Left Down Up */
	return (released & 0x03) | ((released >> 2) & 0x30); /* Start A 0 0 Down Up */
}

u8 bus_r8(u32 addr)
{
	if (addr < 0x400000)
		return addr < ROM_SIZE ? rom[addr] : 0xFF;
	if (addr >= 0xA00000 && addr < 0xA10000) {
		if ((addr & 0x7FFF) < 0x2000)
			return z80ram[addr & 0x1FFF];
		return 0; /* YM2612 status and the rest of the Z80 bus */
	}
	switch (addr) {
	case 0xA10001: return hw_version;
	case 0xA10003: return pad_read(0);
	case 0xA10005: return pad_read(1);
	case 0xA10007: return 0x7F; /* expansion port: nothing attached */
	case 0xA10009:
	case 0xA1000B:
	case 0xA1000D: return 0x40;
	case 0xA11100: return 0;    /* Z80 bus request: always granted */
	case 0xA11101: return 0;
	}
	if (addr >= 0xC00000 && addr < 0xC00020) {
		u16 word = bus_r16(addr & ~1u);
		return (addr & 1) ? (u8)word : (u8)(word >> 8);
	}
	unmapped("byte read", addr);
	return 0xFF;
}

u16 bus_r16(u32 addr)
{
	if (addr < 0x400000) {
		if (addr + 1 < ROM_SIZE)
			return (u16)(rom[addr] << 8 | rom[addr + 1]);
		return 0xFFFF;
	}
	if (addr >= 0xC00000 && addr < 0xC00020) {
		switch (addr & 0x1C) {
		case 0x00: return vdp_data_r();
		case 0x04: return vdp_status_r();
		default:   return 0; /* HV counter */
		}
	}
	return (u16)(bus_r8(addr) << 8 | bus_r8(addr + 1));
}

void bus_w8(u32 addr, u8 value)
{
	if (addr < 0x400000)
		return; /* ROM */
	if (addr >= 0xA00000 && addr < 0xA10000) {
		if ((addr & 0x7FFF) < 0x2000)
			z80ram[addr & 0x1FFF] = value;
		return; /* YM2612 writes: no sound hardware yet */
	}
	switch (addr) {
	case 0xA10003: pad_th[0] = value & 0x40; return;
	case 0xA10005: pad_th[1] = value & 0x40; return;
	case 0xA10007:
	case 0xA10009:
	case 0xA1000B:
	case 0xA1000D: return; /* expansion data and the port control registers */
	}
	if (addr >= 0xA11000 && addr < 0xA11300)
		return; /* Z80 bus request and reset */
	if (addr >= 0xA14000 && addr < 0xA14004)
		return; /* TMSS */
	if (addr >= 0xC00000 && addr < 0xC00020)
		return; /* PSG at $C00011; byte writes to the VDP are not used */
	unmapped("byte write", addr);
}

void bus_w16(u32 addr, u16 value)
{
	if (addr < 0x400000)
		return;
	if (addr >= 0xC00000 && addr < 0xC00020) {
		switch (addr & 0x1C) {
		case 0x00: vdp_data_w(value); return;
		case 0x04: vdp_control_w(value); return;
		default:   return;
		}
	}
	if (addr >= 0xA11000 && addr < 0xA11300)
		return;
	bus_w8(addr, (u8)(value >> 8));
	bus_w8(addr + 1, (u8)value);
}
