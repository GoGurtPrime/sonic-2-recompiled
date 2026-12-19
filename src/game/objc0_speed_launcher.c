/*
 * Object C0 - Speed launcher from WFZ.
 * s2.asm: ObjC0 (Sprite_3BF04) .. loc_3C062.
 */
#include "s2.h"

/* btst / bset / bclr on a byte in memory; each returns the bit's old value */
static bool btst_m(u32 addr, unsigned bit) { return (r8(addr) >> bit) & 1; }
static bool bset_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v | (1u << bit))); return (v >> bit) & 1; }
static bool bclr_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v & ~(1u << bit))); return (v >> bit) & 1; }

/* Sprite_3BF04: */
void ObjC0(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjC0_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC0_Init(); break;
	case 2: ObjC0_Main(); break;
	default: not_yet_fatal("ObjC0: routine outside ObjC0_Index");
	}
}

/* loc_3BF16: */
void ObjC0_Init(void)
{
	SETW(d0, 0x43 << 1);
	LoadSubObject_Part2();
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) << 4);
	if (!btst_m(a0 + status, status_npc_x_flip))
		SETW(d0, -W(d0));
	SETW(d1, r16(a0 + x_pos));
	w16(a0 + objoff_34, W(d1));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + objoff_32, W(d0));
	ObjC0_Main();
}

/* loc_3BF3E: */
void ObjC0_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3BF60 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: loc_3BF66(); break;
	case 2: loc_3BFD8(); break;
	case 4: loc_3C062(); break;
	default: not_yet_fatal("ObjC0: routine_secondary outside off_3BF60");
	}
	SETW(d1, 0x10);
	SETW(d3, 0x11);
	SETW(d4, r16(a0 + x_pos));
	PlatformObject();
	MarkObjGone();
}

void loc_3BF66(void)
{
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, 0xC00);
	w16(a0 + objoff_30, 0x80);
	if (!btst_m(a0 + status, status_npc_x_flip)) {
		w16(a0 + x_vel, -r16(a0 + x_vel));
		w16(a0 + objoff_30, -r16(a0 + objoff_30));
	}
	ObjectMove();
	SETB(d0, r8(a0 + status));
	SETB(d1, B(d0));
	SETB(d1, B(d1) & p1_standing);
	if (B(d1) != 0) {
		a1 = MainCharacter; /* a1=character */
		loc_3BFB4();
	}
	SETB(d0, B(d0) & p2_standing);
	if (B(d0) != 0) {
		a1 = Sidekick; /* a1=character */
		loc_3BFB4();
	}
}

void loc_3BFB4(void)
{
	w16(a1 + inertia, 0);
	w16(a1 + x_vel, 0);
	w16(a1 + x_pos, r16(a0 + x_pos));
	bclr_m(a1 + status, status_player_x_flip);
	if (!btst_m(a0 + status, status_npc_x_flip))
		bset_m(a1 + status, status_player_x_flip);
}

void loc_3BFD8(void)
{
	SETW(d0, r16(a0 + objoff_30));
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d0));
	ObjectMove();
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (btst_m(a0 + status, status_npc_x_flip))
		SETW(d0, -W(d0));
	if ((s16)W(d0) >= 0) {
		loc_3C034();
		return;
	}
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return; /* return_3C01E */
	SETB(d1, B(d0));
	SETB(d1, B(d1) & p1_standing);
	if (B(d1) != 0) {
		a1 = MainCharacter; /* a1=character */
		loc_3BFB4();
	}
	SETB(d0, B(d0) & p2_standing);
	if (B(d0) == 0)
		return; /* return_3C01E */
	a1 = Sidekick; /* a1=character */
	loc_3BFB4();
}

void loc_3C020(void)
{
	w16(a1 + x_vel, r16(a0 + x_vel));
	w16(a1 + y_vel, -0x400);
	bset_m(a1 + status, status_player_in_air);
}

void loc_3C034(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_pos, r16(a0 + objoff_32));
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) != 0) {
		SETB(d1, B(d0));
		SETB(d1, B(d1) & p1_standing);
		if (B(d1) != 0) {
			a1 = MainCharacter; /* a1=character */
			loc_3C020();
		}
		/* loc_3C056: */
		SETB(d0, B(d0) & p2_standing);
		if (B(d0) != 0) {
			a1 = Sidekick; /* a1=character */
			loc_3C020();
		}
	}
	loc_3C062();
}

void loc_3C062(void)
{
	SETW(d0, r16(a0 + x_pos));
	d1 = 4;
	/* if objoff_30(a0) is positive, then set d2 to $FF, else set d2 to $00 */
	SETB(d2, (s16)r16(a0 + objoff_30) >= 0 ? 0xFF : 0x00);
	if ((s16)r16(a0 + objoff_30) >= 0)
		SETW(d1, -W(d1));
	SETW(d0, W(d0) + W(d1));
	if (W(d0) < r16(a0 + objoff_34))
		SETB(d2, ~B(d2));
	if (B(d2) == 0) {
		w8(a0 + routine_secondary, 0);
		SETW(d0, r16(a0 + objoff_34));
	}
	w16(a0 + x_pos, W(d0));
}
