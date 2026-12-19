/*
 * Object C8 - Crawl (shield badnik) from CNZ.
 * s2.asm: ObjC8 (Sprite_3D23E) .. loc_3D416.
 */
#include "s2.h"

static bool btst_m(u32 addr, unsigned bit) { return (r8(addr) >> bit) & 1; }
static bool bset_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v | (1u << bit))); return (v >> bit) & 1; }
static bool bclr_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v & ~(1u << bit))); return (v >> bit) & 1; }
static bool bchg_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v ^ (1u << bit))); return (v >> bit) & 1; }

/* Sprite_3D23E: */
void ObjC8(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3D24C: */
	SETW(d1, r16(ObjC8_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC8_Init(); break;
	case 2: loc_3D27C(); break;
	case 4: loc_3D2A6(); break;
	case 6: loc_3D2D4(); break;
	default: not_yet_fatal("ObjC8: routine outside ObjC8_Index");
	}
}

/* loc_3D254: */
void ObjC8_Init(void)
{
	LoadSubObject();
	w16(a0 + objoff_2A, 0x200);
	d0 = 0x20;
	if (!btst_m(a0 + render_flags, render_flags_x_flip))
		SETW(d0, -W(d0));
	w16(a0 + x_vel, W(d0));
	w8(a0 + y_radius, 30 / 2);
	w8(a0 + x_radius, 32 / 2);
}

void loc_3D27C(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) != 0) {
		ObjectMove();
		loc_3D416();
		a1 = Ani_objC8;
		AnimateSprite();
		MarkObjGone();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_2A, 0x3B);
	MarkObjGone();
}

void loc_3D2A6(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		loc_3D416();
		MarkObjGone();
		return;
	}
	w8(a0 + routine, 2);
	w16(a0 + objoff_2A, 0x200);
	w16(a0 + x_vel, -r16(a0 + x_vel));
	bchg_m(a0 + render_flags, render_flags_x_flip);
	bchg_m(a0 + status, status_npc_x_flip);
	MarkObjGone();
}

void loc_3D2D4(void)
{
	w8(a0 + collision_flags, col_16x16_alt | col_special);
	Obj_GetOrientationToPlayer();
	SETW(d4, W(d2));
	SETW(d2, W(d2) + 0x40);
	if (W(d2) >= 0x80) {
		loc_3D39A();
		return;
	}
	SETW(d3, W(d3) + 0x40);
	if (W(d3) >= 0x80) {
		loc_3D39A();
		return;
	}
	if (bclr_m(a0 + status, status_npc_p1_standing)) {
		loc_3D386();
		return;
	}
	SETB(d0, r8(a0 + collision_property));
	if (B(d0) == 0)
		goto BranchTo18_JmpTo39_MarkObjGone;

	if (bclr_m(a0 + collision_property, 0)) {
		if (r8(a1 + anim) != AniIDSonAni_Roll) {
			loc_3D36C();
			return;
		}
		if (!btst_m(a1 + status, status_player_in_air)) {
			Obj_GetOrientationToPlayer();
			if (btst_m(a0 + render_flags, render_flags_x_flip))
				SETW(d0, W(d0) - 2);
			if (W(d0) != 0) {
				loc_3D390();
				return;
			}
		}
		loc_3D3A4();
	}

	a1 = Sidekick; /* a1=character */
	if (bclr_m(a0 + collision_property, 1)) {
		if (r8(a1 + anim) != AniIDSonAni_Roll) {
			loc_3D36C();
			return;
		}
		if (!btst_m(a1 + status, status_player_in_air)) {
			Obj_GetOrientationToPlayer();
			if (btst_m(a0 + render_flags, render_flags_x_flip))
				SETW(d0, W(d0) - 2);
			if (W(d0) != 0) {
				loc_3D390();
				return;
			}
		}
		loc_3D3A4();
	}
	w8(a0 + collision_property, 0);

BranchTo18_JmpTo39_MarkObjGone:
	MarkObjGone();
}

void loc_3D36C(void)
{
	w8(a0 + collision_flags, col_16x16_alt | col_hurt);
	if (btst_m(a1 + status_secondary, status_secondary_invincible))
		w8(a0 + collision_flags, col_16x16_alt);
	bset_m(a0 + status, status_npc_p1_standing);
	loc_3D386();
}

void loc_3D386(void)
{
	w8(a0 + mapping_frame, 1);
	MarkObjGone();
}

void loc_3D390(void)
{
	w8(a0 + collision_flags, col_16x16_alt);
	MarkObjGone();
}

void loc_3D39A(void)
{
	w8(a0 + routine, r8(a0 + objoff_2C));
	MarkObjGone();
}

void loc_3D3A4(void)
{
	w8(a0 + mapping_frame, 2);
	if (btst_m(a1 + status, status_player_in_air))
		w8(a0 + mapping_frame, 3);
	SETW(d1, r16(a0 + x_pos));
	SETW(d2, r16(a0 + y_pos));
	SETW(d1, W(d1) - r16(a1 + x_pos));
	SETW(d2, W(d2) - r16(a1 + y_pos));
	CalcAngle();
	SETB(d1, r8(Level_frame_counter));
	SETW(d1, W(d1) & 3);
	SETW(d0, W(d0) + W(d1));
	CalcSine();
	d1 = (u32)((s32)(s16)W(d1) * -0x700);
	d1 = (u32)((s32)d1 >> 8);
	w16(a1 + x_vel, W(d1));
	d0 = (u32)((s32)(s16)W(d0) * -0x700);
	d0 = (u32)((s32)d0 >> 8);
	w16(a1 + y_vel, W(d0));
	bset_m(a1 + status, status_player_in_air);
	bclr_m(a1 + status, status_player_rolljumping);
	bclr_m(a1 + status, status_player_pushing);
	w8(a1 + jumping, 0);
	SETW(d0, SndID_Bumper);
	PlaySound();
	/* (an unused rts follows in the original) */
}

void loc_3D416(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x40);
	if (W(d2) >= 0x80)
		return;
	SETW(d3, W(d3) + 0x40);
	if (W(d3) >= 0x80)
		return;
	w8(a0 + objoff_2C, r8(a0 + routine));
	w8(a0 + routine, 6);
	w8(a0 + mapping_frame, 0);
}
