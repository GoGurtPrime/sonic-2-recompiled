/*
 * Object 1E - Spin tube from CPZ.
 * s2.asm: Obj1E (Sprite_2259C) .. loc_22952.
 *
 * objoff_2A = trigger width
 * objoff_2C / objoff_36 = per-character state block (a4) for the main
 * character / sidekick: 0(a4) mode, 1(a4) path, 2(a4) frames to next point,
 * 4(a4) bytes of path left, 6(a4) pointer to the next point.
 */
#include "s2.h"

/* FIX: spin_tube_hurt - a character hurt into a CPZ spin tube stays in the hurt routine and is constantly displaced */

void Obj1E_Init(void);
void Obj1E_Main(void);
void loc_225FC(void);
void loc_2271A(void);
void Obj1E_MoveCharacter(void);
void loc_22784(void);
void loc_227A6(void);
void loc_227FE(void);
void Obj1E_MoveCharacter_2(void);
void loc_22858(void);
void loc_2286A(void);
void loc_22892(void);
void loc_22902(void);
void loc_22952(void);

/* divs.w src,dst: 32/16 signed divide, quotient in the low word and
 * remainder in the high word; on overflow the destination is unchanged. */
static void divs_w(u32 *dst, u16 divisor)
{
	s64 dividend = (s32)*dst;
	s64 dv = (s16)divisor;
	s64 quot, rem;

	if (dv == 0)
		return; /* cannot happen here: the 68000 would take the zero divide trap */
	quot = dividend / dv;
	rem = dividend % dv;
	if (quot < -32768 || quot > 32767)
		return; /* overflow: V set, operand unchanged */
	*dst = ((u32)(u16)rem << 16) | (u16)quot;
}

/* Sprite_2259C: */
void Obj1E(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj1E_Index + EXT16(W(d0))));
	/* JmpTbl_225B8: Obj1E_States: Obj1E_Index */
	switch (index) {
	case 0x0: Obj1E_Init(); break;
	case 0x2: Obj1E_Main(); break;
	default:  not_yet_fatal("Obj1E: routine outside Obj1E_Index");
	}
	SETB(d0, r8(a0 + objoff_2C));
	SETB(d0, B(d0) + r8(a0 + objoff_36));
	if (B(d0) == 0) {
		MarkObjGone3();
		return;
	}
}

/* loc_225C2: LoadSubtype_1E: */
void Obj1E_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) & 6);
	w16(a0 + objoff_2A, r16(word_225BC + EXT16(W(d0))));
	Obj1E_Main();
}

/* The '+' in Obj1E_Main: run the character's current mode. */
static void Obj1E_RunMode(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a4));
	index = W(d0);
	SETW(d0, r16(Obj1E_Modes + EXT16(W(d0))));
	/* off_225F4: Obj1E_Modes */
	switch (index) {
	case 0x0: loc_225FC(); break;
	case 0x2: loc_2271A(); break;
	case 0x4: loc_227FE(); break;
	case 0x6: loc_2286A(); break;
	default:  not_yet_fatal("Obj1E: mode outside Obj1E_Modes");
	}
}

/* loc_225D6: */
void Obj1E_Main(void)
{
	a1 = MainCharacter; /* a1=character */
	a4 = a0 + objoff_2C;
	Obj1E_RunMode();
	a1 = Sidekick; /* a1=character */
	a4 = a0 + objoff_36;
	Obj1E_RunMode();
}

void loc_225FC(void)
{
	if (r16(Debug_placement_mode) != 0)
		return;
	SETW(d2, r16(a0 + objoff_2A));
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (W(d0) >= W(d2))
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	if (W(d1) >= 0x80)
		return;
	if (r8(a1 + anim) == 0x20)
		return;

	d3 = 0;
	if (W(d2) != 0xA0) {
		d3 = 8;
		if (W(d2) != 0x120) {
			d3 = 4;
			SETW(d0, -W(d0));
			SETW(d0, W(d0) + 0x100);
		}
	}
	if (W(d0) < 0x80)
		goto loc_2267E;
	d2 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 2);
	SETW(d0, W(d0) & 0xF);
	SETB(d2, r8(byte_2266E + EXT16(W(d0))));
	if (B(d2) == 2) {
		SETB(d2, r8(Timer_second));
		SETB(d2, B(d2) & 1);
	}
	goto loc_22688;

loc_2267E:
	d2 = 2;
	if (W(d1) >= 0x40)
		goto loc_22688;
	d2 = 3;

loc_22688:
	w8(a4 + 1, B(d2));
	SETW(d2, W(d2) + W(d3));
	SETW(d2, W(d2) + W(d2));
	SETW(d2, W(d2) & 0x1E);
	a2 = off_22980;
	a2 += EXT16(r16(a2 + EXT16(W(d2))));
	w16(a4 + 4, r16(a2));
	a2 += 2;
	w16(a4 + 4, r16(a4 + 4) - 4);
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d4, W(d4) + r16(a0 + x_pos));
	w16(a1 + x_pos, W(d4));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) + r16(a0 + y_pos));
	w16(a1 + y_pos, W(d5));
	w32(a4 + 6, a2);
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d4, W(d4) + r16(a0 + x_pos));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) + r16(a0 + y_pos));
	w8(a4, r8(a4) + 2);
	if (fix.spin_tube_hurt) {
		/* If Sonic/Tails end up getting damaged into a pipe, they will
		 * be constantly displaced due to how the hurt routine works. This
		 * fixes the bug by forcing them back into their normal state. */
		w8(a1 + routine, 2);
	}
	w8(a1 + obj_control, 0x81);
	w8(a1 + anim, AniIDSonAni_Roll);
	w16(a1 + inertia, 0x800);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w8(a0 + status, r8(a0 + status) & (u8)~(1 << status_npc_p1_pushing));
	w8(a1 + status, r8(a1 + status) & (u8)~(1 << status_player_pushing));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + jumping, 0);
	w8(a1 + art_tile, r8(a1 + art_tile) & (u8)~(1 << high_priority_bit));
	SETW(d2, 0x800);
	loc_22902();
	SETW(d0, SndID_Roll);
	PlaySound();
/* return_22718: */
}

void loc_2271A(void)
{
	w8(a4 + 2, r8(a4 + 2) - 1);
	if ((s8)r8(a4 + 2) >= 0) {
		Obj1E_MoveCharacter();
		return;
	}
	a2 = r32(a4 + 6);
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d4, W(d4) + r16(a0 + x_pos));
	w16(a1 + x_pos, W(d4));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) + r16(a0 + y_pos));
	w16(a1 + y_pos, W(d5));
	if ((s8)r8(a4 + 1) < 0)
		a2 -= 8;
	w32(a4 + 6, a2);
	w16(a4 + 4, r16(a4 + 4) - 4);
	if (r16(a4 + 4) == 0) {
		loc_22784();
		return;
	}
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d4, W(d4) + r16(a0 + x_pos));
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d5, W(d5) + r16(a0 + y_pos));
	SETW(d2, 0x800);
	loc_22902();
}

/* update the position of Sonic/Tails in the CPZ tube
 * loc_2275E: */
void Obj1E_MoveCharacter(void)
{
	d2 = r32(a1 + x_pos);
	d3 = r32(a1 + y_pos);
	SETW(d0, r16(a1 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(a1 + y_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a1 + x_pos, d2);
	w32(a1 + y_pos, d3);
}

void loc_22784(void)
{
	if (r8(a4 + 1) >= 4) {
		loc_227A6();
		return;
	}
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xFC);
	SETB(d0, B(d0) + r8(a4 + 1));
	w8(a4 + 1, 4);
	SETB(d0, r8(byte_227BE + EXT16(W(d0))));
	if (B(d0) != 0) {
		loc_22892();
		return;
	}
	loc_227A6();
}

void loc_227A6(void)
{
	w16(a1 + y_pos, r16(a1 + y_pos) & 0x7FF);
	w8(a4, 6);
	w8(a1 + obj_control, 0);
	SETW(d0, SndID_SpindashRelease);
	PlaySound();
}

void loc_227FE(void)
{
	w8(a4 + 2, r8(a4 + 2) - 1);
	if ((s8)r8(a4 + 2) >= 0) {
		Obj1E_MoveCharacter_2();
		return;
	}
	a2 = r32(a4 + 6);
	SETW(d4, r16(a2));
	a2 += 2;
	w16(a1 + x_pos, W(d4));
	SETW(d5, r16(a2));
	a2 += 2;
	w16(a1 + y_pos, W(d5));
	if ((s8)r8(a4 + 1) < 0)
		a2 -= 8;
/* loc_2281C: */
	w32(a4 + 6, a2);
	w16(a4 + 4, r16(a4 + 4) - 4);
	if (r16(a4 + 4) == 0) {
		loc_22858();
		return;
	}
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d2, 0x800);
	loc_22902();
}

/* update the position of Sonic/Tails in the CPZ tube
 * loc_22832: */
void Obj1E_MoveCharacter_2(void)
{
	d2 = r32(a1 + x_pos);
	d3 = r32(a1 + y_pos);
	SETW(d0, r16(a1 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(a1 + y_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a1 + x_pos, d2);
	w32(a1 + y_pos, d3);
}

void loc_22858(void)
{
	w16(a1 + y_pos, r16(a1 + y_pos) & 0x7FF);
	w8(a4, 0);
	SETW(d0, SndID_SpindashRelease);
	PlaySound();
}

void loc_2286A(void)
{
	SETW(d2, r16(a0 + objoff_2A));
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	if (W(d0) >= W(d2))
		goto loc_2288E;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	if (W(d1) >= 0x80)
		goto loc_2288E;
	return;

loc_2288E:
	w8(a4, 0);
}

/* Entered with the flags of the byte in d0 (nonzero). */
void loc_22892(void)
{
	if ((s8)B(d0) >= 0)
		goto loc_228C4;
	SETB(d0, -B(d0));
	w8(a4 + 1, (u8)-4);
	SETW(d0, W(d0) + W(d0));
	a2 = off_22E88;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETW(d0, r16(a2));
	a2 += 2;
	SETW(d0, W(d0) - 4);
	w16(a4 + 4, W(d0));
	a2 = a2 + EXT16(W(d0));
	SETW(d4, r16(a2));
	a2 += 2;
	w16(a1 + x_pos, W(d4));
	SETW(d5, r16(a2));
	a2 += 2;
	w16(a1 + y_pos, W(d5));
	a2 -= 8;
	goto loc_228E4;

loc_228C4:
	SETW(d0, W(d0) + W(d0));
	a2 = off_22E88;
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	w16(a4 + 4, r16(a2));
	a2 += 2;
	w16(a4 + 4, r16(a4 + 4) - 4);
	SETW(d4, r16(a2));
	a2 += 2;
	w16(a1 + x_pos, W(d4));
	SETW(d5, r16(a2));
	a2 += 2;
	w16(a1 + y_pos, W(d5));

loc_228E4:
	w32(a4 + 6, a2);
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d2, 0x800);
	loc_22902();
	SETW(d0, SndID_Roll);
	PlaySound();
	w8(a4, r8(a4) + 2);
}

/* Aim the character at the point (d4,d5) with speed d2 along the major axis. */
void loc_22902(void)
{
	bool lt;

	d0 = 0;
	SETW(d3, W(d2));
	SETW(d0, W(d4));
	lt = (s16)W(d0) < (s16)r16(a1 + x_pos);
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (lt) {
		SETW(d0, -W(d0));
		SETW(d2, -W(d2));
	}
	d1 = 0;
	SETW(d1, W(d5));
	lt = (s16)W(d1) < (s16)r16(a1 + y_pos);
	SETW(d1, W(d1) - r16(a1 + y_pos));
	if (lt) {
		SETW(d1, -W(d1));
		SETW(d3, -W(d3));
	}
	if (W(d1) < W(d0)) {
		loc_22952();
		return;
	}
	d1 = 0;
	SETW(d1, W(d5));
	SETW(d1, W(d1) - r16(a1 + y_pos));
	d1 = d1 << 16 | d1 >> 16;
	divs_w(&d1, W(d3));
	d0 = 0;
	SETW(d0, W(d4));
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (W(d0) != 0) {
		d0 = d0 << 16 | d0 >> 16;
		divs_w(&d0, W(d1));
	}
	w16(a1 + x_vel, W(d0));
	w16(a1 + y_vel, W(d3));
	if ((s16)W(d1) < 0)
		SETW(d1, -W(d1));
	w16(a4 + 2, W(d1));
}

void loc_22952(void)
{
	d0 = 0;
	SETW(d0, W(d4));
	SETW(d0, W(d0) - r16(a1 + x_pos));
	d0 = d0 << 16 | d0 >> 16;
	divs_w(&d0, W(d2));
	d1 = 0;
	SETW(d1, W(d5));
	SETW(d1, W(d1) - r16(a1 + y_pos));
	if (W(d1) != 0) {
		d1 = d1 << 16 | d1 >> 16;
		divs_w(&d1, W(d0));
	}
	w16(a1 + y_vel, W(d1));
	w16(a1 + x_vel, W(d2));
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	w16(a4 + 2, W(d0));
}
