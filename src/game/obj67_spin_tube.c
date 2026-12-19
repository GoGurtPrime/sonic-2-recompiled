/*
 * Object 67 - Spin tube from MTZ.
 * s2.asm: Obj67 (Sprite_2715C) .. loc_273DE (tube position data, Ani_obj67
 * and the mappings stay in ROM).
 *
 * Per character state (a4 = objoff_2C(a0) for Sonic, objoff_36(a0) for Tails):
 *   0(a4) b routine, 1(a4) b sine angle, 2(a4) w timer (high byte counted),
 *   4(a4) w bytes of path left, 6(a4) l pointer into the path.
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

void Obj67_Init(void);
void Obj67_Main(void);
void loc_271BE(void);
void loc_271D0(void);
void loc_27260(void);
void loc_27294(void);
void Obj67_MoveCharacter(void);
void loc_272EE(void);
void loc_27310(void);
void loc_27374(void);
void loc_273C4(void);

/* divs.w src,dst: 32/16 signed division; on overflow the destination is
 * left unchanged (V set). A zero divisor takes the 68000's zero-divide trap,
 * which crashes the original too. */
static void divs_w(u32 *dst, u16 divisor)
{
	int64_t dividend = (s32)*dst, quotient, remainder;
	if (divisor == 0) {
		not_yet_fatal("Obj67: divs.w by zero (ZeroDivide trap)");
		return;
	}
	quotient = dividend / (s16)divisor;
	remainder = dividend % (s16)divisor;
	if (quotient < -0x8000 || quotient > 0x7FFF)
		return;
	*dst = (u32)(u16)remainder << 16 | (u16)quotient;
}

/* Sprite_2715C: */
void Obj67(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj67_Index + EXT16(W(d0))));
	/* off_27184: Obj67_Index */
	switch (W(d0)) {
	case 0: Obj67_Init(); break;
	case 2: Obj67_Main(); break;
	default: not_yet_fatal("Obj67: routine outside Obj67_Index");
	}
	SETB(d0, r8(a0 + objoff_2C));
	SETB(d0, B(d0) + r8(a0 + objoff_36));
	if (B(d0) == 0) {
		MarkObjGone3(); /* JmpTo4_MarkObjGone3 */
		return;
	}
	a1 = Ani_obj67;
	AnimateSprite();
	DisplaySprite();
}

/* loc_27188: */
void Obj67_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj67_MapUnc_27548);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_MtzSpinTubeFlash, 3, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 5);
	Obj67_Main();
}

/* loc_271AC: */
void Obj67_Main(void)
{
	a1 = MainCharacter; /* a1=character */
	a4 = a0 + objoff_2C;
	loc_271BE();
	a1 = Sidekick; /* a1=character */
	a4 = a0 + objoff_36;
	loc_271BE();
}

void loc_271BE(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a4));
	index = W(d0);
	SETW(d0, r16(off_271CA + EXT16(W(d0))));
	/* off_271CA: */
	switch (index) {
	case 0: loc_271D0(); break;
	case 2: loc_27260(); break;
	case 4: loc_27294(); break;
	default: not_yet_fatal("Obj67: state outside off_271CA");
	}
}

void loc_271D0(void)
{
	if (r16(Debug_placement_mode) != 0)
		return;
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 3);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, W(d0) + 0xA);
	if (W(d0) >= 0x10)
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) + 0x20);
	if (W(d1) >= 0x40)
		return;
	if (r8(a1 + obj_control) != 0)
		return;
	w8(a4, r8(a4) + 2);
	w8(a1 + obj_control, 0x81);
	w8(a1 + anim, AniIDSonAni_Roll);
	w16(a1 + inertia, 0x800);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_p1_pushing));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	w8(a4 + 1, 0);
	SETW(d0, SndID_Roll);
	PlaySound();
	w16(a0 + anim, (1 << 8) | (0 << 0));
/* return_2725E: */
}

void loc_27260(void)
{
	SETB(d0, r8(a4 + 1));
	w8(a4 + 1, r8(a4 + 1) + 2);
	CalcSine();
	SETW(d0, (s16)W(d0) >> 5);
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - W(d0));
	w16(a1 + y_pos, W(d2));
	if (r8(a4 + 1) == 0x80) {
		loc_27310();
		w8(a4, r8(a4) + 2);
		SETW(d0, SndID_SpindashRelease);
		PlaySound();
	}
}

void loc_27294(void)
{
	w8(a4 + 2, r8(a4 + 2) - 1);
	if ((s8)r8(a4 + 2) >= 0) {
		Obj67_MoveCharacter();
		return;
	}
	a2 = r32(a4 + 6);
	SETW(d4, r16(a2));
	a2 += 2;
	w16(a1 + x_pos, W(d4));
	SETW(d5, r16(a2));
	a2 += 2;
	w16(a1 + y_pos, W(d5));
	if ((s8)r8(a0 + subtype) < 0)
		a2 -= 8; /* subq.w #8,a2 */
	w32(a4 + 6, a2);
	w16(a4 + 4, r16(a4 + 4) - 4);
	if (r16(a4 + 4) == 0) {
		loc_272EE();
		return;
	}
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d2, 0x1000);
	loc_27374();
}

/* update the position of Sonic/Tails in the MTZ tube
 * loc_272C8: */
void Obj67_MoveCharacter(void)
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

void loc_272EE(void)
{
	w16(a1 + y_pos, r16(a1 + y_pos) & 0x7FF);
	w8(a4, 0);
	w8(a1 + obj_control, 0);
	if (r8(a0 + subtype) & (1 << 4))
		return;
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
}

void loc_27310(void)
{
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0) {
		SETB(d0, -B(d0));
		SETW(d0, W(d0) & 0xF);
		SETW(d0, W(d0) + W(d0));
		a2 = off_273F2;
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
		a2 -= 8; /* subq.w #8,a2 */
	} else {
	/* loc_27344: */
		SETW(d0, W(d0) & 0xF);
		SETW(d0, W(d0) + W(d0));
		a2 = off_273F2;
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
	}
/* loc_27368: */
	w32(a4 + 6, a2);
	SETW(d4, r16(a2));
	a2 += 2;
	SETW(d5, r16(a2));
	a2 += 2;
	SETW(d2, 0x1000);
	loc_27374();
}

void loc_27374(void)
{
	bool ge;

	d0 = 0;
	SETW(d3, W(d2));
	SETW(d0, W(d4));
	ge = (s16)W(d0) >= (s16)r16(a1 + x_pos); /* bge after sub.w */
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (!ge) {
		SETW(d0, -W(d0));
		SETW(d2, -W(d2));
	}
/* loc_27384: */
	d1 = 0;
	SETW(d1, W(d5));
	ge = (s16)W(d1) >= (s16)r16(a1 + y_pos);
	SETW(d1, W(d1) - r16(a1 + y_pos));
	if (!ge) {
		SETW(d1, -W(d1));
		SETW(d3, -W(d3));
	}
/* loc_27392: */
	if (W(d1) < W(d0)) {
		loc_273C4();
		return;
	}
	d1 = 0;
	SETW(d1, W(d5));
	SETW(d1, W(d1) - r16(a1 + y_pos));
	SWAP(d1);
	divs_w(&d1, W(d3));
	d0 = 0;
	SETW(d0, W(d4));
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (W(d0) != 0) {
		SWAP(d0);
		divs_w(&d0, W(d1));
	}
/* loc_273B0: */
	w16(a1 + x_vel, W(d0));
	w16(a1 + y_vel, W(d3));
	if ((s16)W(d1) < 0) /* abs.w d1 */
		SETW(d1, -W(d1));
	w16(a4 + 2, W(d1));
}

void loc_273C4(void)
{
	d0 = 0;
	SETW(d0, W(d4));
	SETW(d0, W(d0) - r16(a1 + x_pos));
	SWAP(d0);
	divs_w(&d0, W(d2));
	d1 = 0;
	SETW(d1, W(d5));
	SETW(d1, W(d1) - r16(a1 + y_pos));
	if (W(d1) != 0) {
		SWAP(d1);
		divs_w(&d1, W(d0));
	}
/* loc_273DE: */
	w16(a1 + y_vel, W(d1));
	w16(a1 + x_vel, W(d2));
	if ((s16)W(d0) < 0) /* abs.w d0 */
		SETW(d0, -W(d0));
	w16(a4 + 2, W(d0));
}
