/*
 * Pseudo-object to do collision with (and initialize?) the special bumpers in CNZ.
 * These are the bumpers that are part of the level layout but have object-like collision.
 * s2.asm: SpecialCNZBumpers (loc_173BC) .. loc_177FA. The bumper lists
 * (SpecialCNZBumpers_Act1/Act2) stay in ROM.
 */
#include "s2.h"

/* FIX: cnz_bumper_duck_check - The CNZ wall bumpers only recognise one of Sonic's ducking frames, and none of Tails' */

/* -	lea next_bumper(aN),aN / +	cmp.w bumper_x(aN),d4 / bhi.s - */
#define SKIP_FORWARD(reg) while (W(d4) > r16(reg + bumper_x)) reg += next_bumper
/* -	subq.w #next_bumper,aN / +	cmp.w prev_bumper_x(aN),d4 / bls.s - */
#define SKIP_BACK(reg) while (W(d4) <= r16(reg + prev_bumper_x)) reg -= next_bumper

/* move.w (camera).w,d4 / subq.w #8,d4 / bhi.s + / moveq #1,d4 */
static void left_edge(u32 camera)
{
	SETW(d4, r16(camera));
	{
		bool higher = W(d4) > 8;
		SETW(d4, W(d4) - 8);
		if (!higher)
			d4 = 1;
	}
}

/* loc_173BC: */
void SpecialCNZBumpers(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(CNZ_Bumper_routine));
	index = W(d0);
	SETW(d0, r16(SpecialCNZBumpers_Index + index));
	/* off_173CA: SpecialCNZBumpers_Index */
	switch (index) {
	case 0: SpecialCNZBumpers_Init(); break;
	case 2: SpecialCNZBumpers_Main(); break;
	default: break; /* (never happens: the routine is only ever 0 or 2) */
	}
}

/* loc_173CE: */
void SpecialCNZBumpers_Init(void)
{
	w8(CNZ_Bumper_routine, r8(CNZ_Bumper_routine) + 2);
	a1 = SpecialCNZBumpers_Act1;
	if (r8(Current_Act) != 0)
		a1 = SpecialCNZBumpers_Act2;
	left_edge(Camera_X_pos);
	SKIP_FORWARD(a1);
	w32(CNZ_Visible_bumpers_start, a1);
	w32(CNZ_Visible_bumpers_start_P2, a1);
	SETW(d4, W(d4) + 0x150);
	SKIP_FORWARD(a1);
	w32(CNZ_Visible_bumpers_end, a1);
	w32(CNZ_Visible_bumpers_end_P2, a1);
	w8(CNZ_Bumper_UnkFlag, 1);
}

/* loc_17422: */
void SpecialCNZBumpers_Main(void)
{
	a1 = r32(CNZ_Visible_bumpers_start);
	left_edge(Camera_X_pos);
	SKIP_FORWARD(a1);
	SKIP_BACK(a1);
	w32(CNZ_Visible_bumpers_start, a1);
	a2 = r32(CNZ_Visible_bumpers_end);
	SETW(d4, W(d4) + 0x150);
	SKIP_FORWARD(a2);
	SKIP_BACK(a2);
	w32(CNZ_Visible_bumpers_end, a2);
	if (r16(Two_player_mode) == 0) {
		w32(CNZ_Visible_bumpers_start_P2, a1);
		w32(CNZ_Visible_bumpers_end_P2, a2);
		return;
	}
	a1 = r32(CNZ_Visible_bumpers_start_P2);
	left_edge(Camera_X_pos_P2);
	SKIP_FORWARD(a1);
	SKIP_BACK(a1);
	w32(CNZ_Visible_bumpers_start_P2, a1);
	a2 = r32(CNZ_Visible_bumpers_end_P2);
	SETW(d4, W(d4) + 0x150);
	SKIP_FORWARD(a2);
	SKIP_BACK(a2);
	w32(CNZ_Visible_bumpers_end_P2, a2);
}

void Check_CNZ_bumpers(void)
{
	bool carry;
	u32 sum;

	a1 = r32(CNZ_Visible_bumpers_start);
	a2 = r32(CNZ_Visible_bumpers_end);
	if (a0 != MainCharacter) {
		a1 = r32(CNZ_Visible_bumpers_start_P2);
		a2 = r32(CNZ_Visible_bumpers_end_P2);
	}
	if (a2 == a1)
		return;
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	SETW(d2, W(d2) - 9);
	d5 = 0;
	SETB(d5, r8(a0 + y_radius));
	SETB(d5, B(d5) - 3);
	SETW(d3, W(d3) - W(d5));
	if (fix.cnz_bumper_duck_check
	    ? r8(a0 + anim) == AniIDSonAni_Duck /* is Sonic ducking? */
	    /* This logic only works for Sonic, not Tails. Also, it only applies
	     * to the last frame of his ducking animation. This is a leftover from
	     * Sonic 1, where Sonic's ducking animation only had one frame. */
	    : r8(a0 + mapping_frame) == 0x4D) {
		SETW(d3, W(d3) + 0xC);
		d5 = 0xA;
	}
	SETW(d4, 0x12);
	SETW(d5, W(d5) + W(d5));

	/* CNZ_Bumper_loop: */
	do {
		SETW(d0, r16(a1 + bumper_id));
		SETW(d0, W(d0) & 0xE);
		a3 = byte_17558 + EXT16(W(d0));
		d1 = 0;
		SETB(d1, r8(a3));
		a3 += 1;
		SETW(d0, r16(a1 + bumper_x));
		SETW(d0, W(d0) - W(d1));
		carry = W(d0) < W(d2);
		SETW(d0, W(d0) - W(d2));
		if (carry) {
			SETW(d1, W(d1) + W(d1));
			sum = (u32)W(d0) + W(d1);
			SETW(d0, sum);
			if (sum <= 0xFFFF)
				goto CNZ_Bumper_next;
		} else {
			/* loc_17530: */
			if (W(d0) > W(d4))
				goto CNZ_Bumper_next;
		}

		/* loc_17536: */
		d1 = 0;
		SETB(d1, r8(a3));
		a3 += 1;
		SETW(d0, r16(a1 + bumper_y));
		SETW(d0, W(d0) - W(d1));
		carry = W(d0) < W(d3);
		SETW(d0, W(d0) - W(d3));
		if (carry) {
			SETW(d1, W(d1) + W(d1));
			sum = (u32)W(d0) + W(d1);
			SETW(d0, sum);
			if (sum > 0xFFFF)
				goto loc_17564;
			goto CNZ_Bumper_next;
		}
		/* loc_17550: */
		if (W(d0) > W(d5))
			goto CNZ_Bumper_next;
		goto loc_17564;

	CNZ_Bumper_next:
		a1 += next_bumper;
	} while (a2 != a1);
	/* return_17578: */
	return;

loc_17564:
	SETW(d0, r16(a1));
	{
		u16 index = W(d0);
		SETW(d0, r16(off_1757A + index));
		/* off_1757A: */
		switch (index) {
		case 0x0: loc_17586(); break;
		case 0x2: loc_17638(); break;
		case 0x4: loc_1769E(); break;
		case 0x6: loc_176F6(); break;
		case 0x8: loc_1774C(); break;
		case 0xA: loc_177A4(); break;
		default: break; /* (the bumper lists hold no other type) */
		}
	}
}

/* d0 = bumper's position minus the character's, on one axis */
#define DELTA(field) do { SETW(d0, r16(a1 + bumper_##field)); SETW(d0, W(d0) - r16(a0 + field##_pos)); } while (0)
#define NEG_D0() SETW(d0, -W(d0))

void loc_17586(void)
{
	bool carry;

	DELTA(y);
	NEG_D0();
	if ((s16)W(d0) >= 0x20) {
		w16(a0 + y_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_175A0: */
	DELTA(x);
	NEG_D0();
	if ((s16)W(d0) >= 0x20) {
		w16(a0 + x_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_175BA: */
	DELTA(x);
	if ((s16)W(d0) >= 0x20)
		SETW(d0, 0x20);
	/* loc_175CC: */
	SETW(d0, W(d0) + r16(a1 + bumper_y));
	SETW(d0, W(d0) - 8);
	SETW(d1, r16(a0 + y_pos));
	SETW(d1, W(d1) + 0xE);
	carry = W(d0) < W(d1);
	SETW(d0, W(d0) - W(d1));
	if (!carry)
		return; /* return_175E8 */
	SETW(d3, 0x20);
	loc_175EA();
	loc_177FA();
}

void loc_175EA(void)
{
	SETW(d1, r16(a0 + x_vel));
	SETW(d2, r16(a0 + y_vel));
	CalcAngle();
	w8(unk_FFDC, B(d0));
	SETW(d0, W(d0) - W(d3));
	/* mvabs.w d0,d1 */
	SETW(d1, W(d0));
	if ((s16)W(d1) < 0)
		SETW(d1, -W(d1));
	SETW(d0, -W(d0));
	SETW(d0, W(d0) + W(d3));
	w8(unk_FFDD, B(d0));
	w8(unk_FFDF, B(d1));
	if (B(d1) >= 0x38)
		SETW(d0, W(d3));
	/* loc_17618: */
	w8(unk_FFDE, B(d0));
	CalcSine();
	d1 = (u32)((s32)(s16)W(d1) * -0xA00);
	d1 = (u32)((s32)d1 >> 8);
	w16(a0 + x_vel, W(d1));
	d0 = (u32)((s32)(s16)W(d0) * -0xA00);
	d0 = (u32)((s32)d0 >> 8);
	w16(a0 + y_vel, W(d0));
}

void loc_17638(void)
{
	bool carry;

	DELTA(y);
	NEG_D0();
	if ((s16)W(d0) >= 0x20) {
		w16(a0 + y_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_17652: */
	DELTA(x);
	if ((s16)W(d0) >= 0x20) {
		w16(a0 + x_vel, (u16)-0xA00);
		loc_177FA();
		return;
	}
	/* loc_1766A: */
	DELTA(x);
	NEG_D0();
	if ((s16)W(d0) >= 0x20)
		SETW(d0, 0x20);
	/* loc_1767E: */
	SETW(d0, W(d0) + r16(a1 + bumper_y));
	SETW(d0, W(d0) - 8);
	SETW(d1, r16(a0 + y_pos));
	SETW(d1, W(d1) + 0xE);
	carry = W(d0) < W(d1);
	SETW(d0, W(d0) - W(d1));
	if (!carry)
		return; /* return_1769C */
	SETW(d3, 0x60);
	loc_175EA();
	loc_177FA();
}

void loc_1769E(void)
{
	DELTA(y);
	NEG_D0();
	if ((s16)W(d0) >= 8) {
		w16(a0 + y_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_176B8: */
	DELTA(x);
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + x_vel, (u16)-0xA00);
		loc_177FA();
		return;
	}
	/* loc_176D0: */
	NEG_D0();
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + x_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_176E2: */
	SETW(d3, 0x38);
	if ((s16)W(d0) >= 0)
		SETW(d3, 0x48);
	/* loc_176EE: */
	loc_175EA();
	loc_177FA();
}

void loc_176F6(void)
{
	DELTA(y);
	if ((s16)W(d0) >= 8) {
		w16(a0 + y_vel, (u16)-0xA00);
		loc_177FA();
		return;
	}
	/* loc_1770E: */
	DELTA(x);
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + x_vel, (u16)-0xA00);
		loc_177FA();
		return;
	}
	/* loc_17726: */
	NEG_D0();
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + x_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_17738: */
	SETW(d3, 0xC8);
	if ((s16)W(d0) >= 0)
		SETW(d3, 0xB8);
	/* loc_17744: */
	loc_175EA();
	loc_177FA();
}

void loc_1774C(void)
{
	DELTA(x);
	NEG_D0();
	if ((s16)W(d0) >= 8) {
		w16(a0 + x_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_17766: */
	DELTA(y);
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + y_vel, (u16)-0xA00);
		loc_177FA();
		return;
	}
	/* loc_1777E: */
	NEG_D0();
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + x_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_17790: */
	SETW(d3, 8);
	if ((s16)W(d0) >= 0)
		SETW(d3, 0xF8);
	/* loc_1779C: */
	loc_175EA();
	loc_177FA();
}

void loc_177A4(void)
{
	DELTA(x);
	if ((s16)W(d0) >= 8) {
		w16(a0 + x_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_177BC: */
	DELTA(y);
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + y_vel, (u16)-0xA00);
		loc_177FA();
		return;
	}
	/* loc_177D4: */
	NEG_D0();
	if ((s16)W(d0) >= 0x40) {
		w16(a0 + x_vel, 0xA00);
		loc_177FA();
		return;
	}
	/* loc_177E6: */
	SETW(d3, 0x78);
	if ((s16)W(d0) >= 0)
		SETW(d3, 0x88);
	/* loc_177F2: */
	loc_175EA();
	loc_177FA();
}

void loc_177FA(void)
{
	w8(a0 + status, r8(a0 + status) | (1 << status_player_in_air));
	w8(a0 + status, r8(a0 + status) & ~(1 << status_player_rolljumping));
	w8(a0 + status, r8(a0 + status) & ~(1 << status_player_pushing));
	w8(a0 + jumping, 0);
	SETW(d0, SndID_LargeBumper);
	/* This line unintentionally acts as a boundary marker for the below
	 * bumper data. Changes to this instruction, or the location of
	 * `PlaySound`, may cause Casino Night Zone Act 1 to crash. (The data is
	 * read from the ROM image here, where that instruction still sits in
	 * front of it.) */
	PlaySound();
}
