/*
 * Object B5 - Horizontal propeller from WFZ.
 * s2.asm: ObjB5 (Sprite_3B3FA), ObjB5_Init, ObjB5_Main, ObjB5_Animate,
 * ObjB5_CheckPlayers, ObjB5_CheckPlayer.
 */
#include "s2.h"

void ObjB5_Init(void);
void ObjB5_Main(void);
void ObjB5_Animate(void);
void ObjB5_CheckPlayers(void);
void ObjB5_CheckPlayer(void);

/* Sprite_3B3FA: */
void ObjB5(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3B408: ObjB5_Index */
	SETW(d1, r16(ObjB5_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB5_Init(); break;
	case 0x2: ObjB5_Main(); break;    /* used in WFZ */
	case 0x4: ObjB5_Animate(); break; /* used in SCZ, no effect on players */
	default:  not_yet_fatal("ObjB5: routine outside ObjB5_Index");
	}
}

/* loc_3B40E: */
void ObjB5_Init(void)
{
	LoadSubObject();
	w8(a0 + anim, 4);
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) - 0x64);
	w8(a0 + routine, B(d0));
}

/* loc_3B426: */
void ObjB5_Main(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3B442 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB5_CheckPlayers(); break;
	default:  not_yet_fatal("ObjB5: routine_secondary outside off_3B442");
	}
	a1 = Ani_objB5;
	AnimateSprite();
	MarkObjGone();
}

/* loc_3B448: */
void ObjB5_Animate(void)
{
	a1 = Ani_objB5;
	AnimateSprite();
	MarkObjGone();
}

/* loc_3B456: */
void ObjB5_CheckPlayers(void)
{
	if (r8(a0 + anim) != 4)
		return;
	a1 = MainCharacter; /* a1=character */
	ObjB5_CheckPlayer();
	a1 = Sidekick; /* a1=character */
	ObjB5_CheckPlayer();
}

/* loc_3B46A: */
void ObjB5_CheckPlayer(void)
{
	bool borrow;

	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x40);
	if (W(d0) >= 0x80)
		return;
	d1 = 0;
	SETB(d1, r8(Oscillating_Data + 0x14));
	SETW(d1, W(d1) + r16(a1 + y_pos));
	SETW(d1, W(d1) + 0x60);
	borrow = W(d1) < r16(a0 + y_pos);
	SETW(d1, W(d1) - r16(a0 + y_pos));
	if (borrow)
		return;
	if (W(d1) >= 0x90)
		return;
	borrow = W(d1) < 0x60;
	SETW(d1, W(d1) - 0x60);
	if (!borrow) {
		SETW(d1, ~W(d1));
		SETW(d1, W(d1) + W(d1));
	}
	SETW(d1, W(d1) + 0x60);
	SETW(d1, -W(d1));
	SETW(d1, (u16)((s16)W(d1) >> 4));
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d1));
	w8(a1 + status, r8(a1 + status) | (1 << status_player_in_air));
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 1);
	if (r8(a1 + flip_angle) != 0)
		return;
	w8(a1 + flip_angle, 1);
	w8(a1 + anim, AniIDSonAni_Float2);
	w8(a1 + flips_remaining, 0x7F);
	w8(a1 + flip_speed, 8);
}
