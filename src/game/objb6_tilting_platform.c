/*
 * Object B6 - Tilting platform from WFZ.
 * s2.asm: ObjB6 (Sprite_3B5D0) .. loc_3B7F8, including the shared helpers
 * loc_3B77E (subtype -> timer), loc_3B790/loc_3B7A6 (solid object) and
 * loc_3B7BC (drop standing players), which ObjB2, ObjBD and ObjBE also use.
 */
#include "s2.h"

#ifndef signextendB
#define signextendB(v) ((u32)(s32)(s8)(v))
#endif

/* FIX: drop_player_status_bit - loc_3B7BC clears the NPC 'p2_standing' status bit on the sidekick instead of the player's 'on_object' bit */

void ObjB6_Init(void);
void loc_3B602(void);
void loc_3B61C(void);
void loc_3B624(void);
void loc_3B638(void);
void loc_3B644(void);
void loc_3B64E(void);
void loc_3B65C(void);
void loc_3B674(void);
void loc_3B6A6(void);
void loc_3B6C8(void);
void loc_3B6E2(void);
void loc_3B6FE(void);
void loc_3B72C(void);
void loc_3B736(void);
void loc_3B73C(void);
void loc_3B756(void);
void loc_3B764(void);
void loc_3B770(void);
void loc_3B77E(void);
void loc_3B790(void);
void loc_3B7A6(void);
void loc_3B7BC(void);
void loc_3B7F8(void);

/* Sprite_3B5D0: */
void ObjB6(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3B5DE: ObjB6_Index */
	SETW(d1, r16(ObjB6_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: ObjB6_Init(); break;
	case 0x2: loc_3B602(); break;
	case 0x4: loc_3B65C(); break;
	case 0x6: loc_3B6C8(); break;
	case 0x8: loc_3B73C(); break;
	default:  not_yet_fatal("ObjB6: routine outside ObjB6_Index");
	}
}

/* loc_3B5E8: */
void ObjB6_Init(void)
{
	d0 = 0;
	SETB(d0, 0x35 << 1);
	LoadSubObject_Part2();
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) & 6);
	SETB(d0, B(d0) + 2);
	w8(a0 + routine, B(d0));
}

void loc_3B602(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3B614 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3B61C(); break;
	case 0x2: loc_3B624(); break;
	case 0x4: loc_3B644(); break;
	case 0x6: loc_3B64E(); break;
	default:  not_yet_fatal("ObjB6: routine_secondary outside off_3B614");
	}
	MarkObjGone();
}

void loc_3B61C(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	loc_3B77E();
}

void loc_3B624(void)
{
	loc_3B790();
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0xF0);
	if (B(d0) == r8(a0 + subtype)) {
		loc_3B638();
		return;
	}
}

void loc_3B638(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 0);
	loc_3B7BC();
}

void loc_3B644(void)
{
	a1 = Ani_objB6;
	AnimateSprite();
}

void loc_3B64E(void)
{
	w8(a0 + routine_secondary, 2);
	w16(a0 + objoff_2A, 0xC0);
}

void loc_3B65C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3B66E + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3B61C(); break;
	case 0x2: loc_3B674(); break;
	case 0x4: loc_3B6A6(); break;
	default:  not_yet_fatal("ObjB6: routine_secondary outside off_3B66E");
	}
	MarkObjGone();
}

void loc_3B674(void)
{
	loc_3B790();
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2A, 0x20);
	w8(a0 + anim, 3);
	w8(a0 + anim_frame, 0);
	w8(a0 + anim_frame_duration, 0);
	loc_3B7BC();
	loc_3B7F8();
	d0 = signextendB(SndID_Fire);
	PlaySound();
}

void loc_3B6A6(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if ((s8)r8(a0 + objoff_2A) >= 0) {
		a1 = Ani_objB6;
		AnimateSprite();
		return;
	}
	w8(a0 + routine_secondary, 2);
	w8(a0 + mapping_frame, 0);
	w16(a0 + objoff_2A, 0xC0);
}

void loc_3B6C8(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3B6DA + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3B6E2(); break;
	case 0x2: loc_3B6FE(); break;
	case 0x4: loc_3B72C(); break;
	case 0x6: loc_3B736(); break;
	default:  not_yet_fatal("ObjB6: routine_secondary outside off_3B6DA");
	}
	MarkObjGone();
}

void loc_3B6E2(void)
{
	loc_3B790();
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x10);
}

void loc_3B6FE(void)
{
	loc_3B790();
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 0);
	Obj_GetOrientationToPlayer();
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_x_flip));
	if (W(d0) == 0)
		w8(a0 + status, r8(a0 + status) | (1 << status_npc_x_flip));
	loc_3B7BC();
}

void loc_3B72C(void)
{
	a1 = Ani_objB6;
	AnimateSprite();
}

void loc_3B736(void)
{
	w8(a0 + routine_secondary, 0);
}

void loc_3B73C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_3B74E + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_3B756(); break;
	case 0x2: loc_3B764(); break;
	case 0x4: loc_3B644(); break;
	case 0x6: loc_3B64E(); break;
	default:  not_yet_fatal("ObjB6: routine_secondary outside off_3B74E");
	}
	MarkObjGone();
}

void loc_3B756(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 2);
	loc_3B77E();
}

void loc_3B764(void)
{
	loc_3B7A6();
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_3B770();
		return;
	}
}

void loc_3B770(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 4);
	loc_3B7BC();
}

void loc_3B77E(void)
{
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF0);
	w8(a0 + subtype, B(d0));
	w16(a0 + objoff_2A, W(d0));
}

void loc_3B790(void)
{
	u16 saved_x = r16(a0 + x_pos);
	SETW(d1, 0x23);
	SETW(d2, 4);
	SETW(d3, 4);
	SETW(d4, saved_x);
	SolidObject();
}

void loc_3B7A6(void)
{
	u16 saved_x = r16(a0 + x_pos);
	SETW(d1, 0xF);
	SETW(d2, 0x18);
	SETW(d3, 0x18);
	SETW(d4, saved_x);
	SolidObject();
}

void loc_3B7BC(void)
{
	u8 old;

	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return; /* return_3B7F6 */
	old = r8(a0 + status);
	w8(a0 + status, old & ~(1 << p1_standing_bit));
	if (old & (1 << p1_standing_bit)) {
		a1 = MainCharacter; /* a1=character */
		if (fix.drop_player_status_bit) {
			w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
		} else {
			/* This is the wrong constant; it is for NPCs, not the player! */
			w8(a1 + status, r8(a1 + status) & ~(1 << status_npc_p1_standing));
		}
		w8(a1 + status, r8(a1 + status) | (1 << status_player_in_air));
	}
	/* loc_3B7DE: */
	old = r8(a0 + status);
	w8(a0 + status, old & ~(1 << p2_standing_bit));
	if (!(old & (1 << p2_standing_bit)))
		return; /* return_3B7F6 */
	a1 = Sidekick; /* a1=character */
	if (fix.drop_player_status_bit) {
		w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	} else {
		/* This is the wrong constant; it is for NPCs, not the player! */
		w8(a1 + status, r8(a1 + status) & ~(1 << status_npc_p2_standing));
	}
	w8(a1 + status, r8(a1 + status) | (1 << status_player_in_air));
}

void loc_3B7F8(void)
{
	if (!AllocateObjectAfterCurrent())
		return;
	w8(a1 + id, ObjID_VerticalLaser); /* load objB7 (huge unused vertical laser!) */
	w8(a1 + subtype, 0x72); /* <== ObjB7_SubObjData */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
}
