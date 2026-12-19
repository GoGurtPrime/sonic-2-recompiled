/*
 * Object C7 - Eggrobo (final boss) from Death Egg, and Object 8A - Sonic
 * Team Presents/Credits (leftover from S1).
 * s2.asm: ObjC7 (Sprite_3D4C8) .. ObjC7_PositionChildren (loc_3E2A8),
 * loc_3E1AA's group animation player, and Obj8A (Sprite_3EAC8).
 *
 * Scale_2x and its helpers (loc_3E89E..loc_3E9F2, also in this part of
 * s2.asm) are translated in obj_sega.c, which is their only user.
 */
#include "s2.h"

/* moveq #signextendB(id),d0 */
#define signextendB(v) ((u32)(s32)(s8)(v))

/* FIX: eggrobo_ending_fadeout - the ending's MusID_FadeOut goes through PlaySound, which is clogged by explosion sounds, so the music never fades */

bool ObjC7_CheckHit(void);
bool ObjC7_Beaten(void);
bool loc_3E1AA(void);
bool loc_3E23E(void);
bool loc_3E252(void);
bool loc_3E27E(void);

/* Sprite_3D4C8: */
void ObjC7(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(ObjC7_Index + EXT16(W(d0))));
	/* off_3D4D6: ObjC7_Index */
	switch (index) {
	case 0x00: ObjC7_Init(); break;
	case 0x02: ObjC7_Body(); break;
	case 0x04: ObjC7_Shoulder(); break;
	case 0x06: ObjC7_FrontLowerLeg(); break;
	case 0x08: ObjC7_FrontForearm(); break;
	case 0x0A: ObjC7_Arm(); break;
	case 0x0C: ObjC7_FrontThigh(); break;
	case 0x0E: ObjC7_Head(); break;
	case 0x10: ObjC7_Jet(); break;
	case 0x12: ObjC7_BackLowerLeg(); break;
	case 0x14: ObjC7_BackForearm(); break;
	case 0x16: ObjC7_BackThigh(); break;
	case 0x18: ObjC7_TargettingSensor(); break;
	case 0x1A: ObjC7_TargettingLock(); break;
	case 0x1C: ObjC7_EggmanBomb(); break;
	case 0x1E: ObjC7_FallingPieces(); break;
	case 0x20: ObjC7_SetupEnding(); break;
	default:   not_yet_fatal("ObjC7: routine outside ObjC7_Index");
	}
}

/* loc_3D4F8: */
void ObjC7_Init(void)
{
	a1 = ObjC7_SubObjData;
	LoadSubObject_Part3();
	w8(a0 + routine, r8(a0 + subtype));
}

/* ===========================================================================
 * loc_3D508 */
void ObjC7_Body(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3D51A + EXT16(W(d0))));
	switch (index) {
	case 0x0: loc_3D52A(); break;
	case 0x2: loc_3D5A8(); break;
	case 0x4: loc_3D5C2(); break;
	case 0x6: loc_3D5EA(); break;
	case 0x8: loc_3D62E(); break;
	case 0xA: loc_3D640(); break;
	case 0xC: loc_3D684(); break;
	case 0xE: loc_3D8D2(); break;
	default:  not_yet_fatal("ObjC7_Body: routine_secondary outside off_3D51A");
	}
	DisplaySprite();
}

void loc_3D52A(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 3);
	w8(a0 + priority, 5);
	a2 = ChildObjC7_Shoulder;
	LoadChildObject();
	a2 = ChildObjC7_FrontForearm;
	LoadChildObject();
	a2 = ChildObjC7_FrontLowerLeg;
	LoadChildObject();
	a2 = ChildObjC7_Arm;
	LoadChildObject();
	a2 = ChildObjC7_FrontThigh;
	LoadChildObject();
	a2 = ChildObjC7_Head;
	LoadChildObject();
	a2 = ChildObjC7_Jet;
	LoadChildObject();
	a2 = ChildObjC7_BackLowerLeg;
	LoadChildObject();
	a2 = ChildObjC7_BackForearm;
	LoadChildObject();
	a2 = ChildObjC7_BackThigh;
	LoadChildObject();
	a1 = ObjC7_ChildDeltas;
	ObjC7_PositionChildren();
}

void loc_3D5A8(void)
{
	if (!(r8(a0 + status) & (1 << status_npc_misc)))
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim_frame_duration, 60);
	d0 = signextendB(MusID_FadeOut);
	PlaySound();
}

void loc_3D5C2(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim_frame_duration, 0x79);
	w16(a0 + y_vel, (u16)-0x100);
	a1 = EXT16(r16(a0 + objoff_38)); /* a1=object */
	w8(a1 + routine_secondary, 4);
	d0 = signextendB(MusID_EndBoss);
	PlayMusic();
}

void loc_3D5EA(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if (r8(a0 + anim_frame_duration) != 0) {
		d0 = signextendB(SndID_Rumbling);
		PlaySound();
		ObjectMove();
		a1 = ObjC7_ChildDeltas;
		ObjC7_PositionChildren();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_vel, 0);
	w8(a0 + anim_frame_duration, 0x1F);
	w8(a0 + collision_flags, col_64x64);
	w8(a0 + collision_property, 0xC);
	ObjC7_InitCollision();
	a1 = EXT16(r16(a0 + objoff_38)); /* a1=object */
	w8(a1 + routine_secondary, 6);
}

void loc_3D62E(void)
{
	if (ObjC7_CheckHit())
		return;
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
}

void loc_3D640(void)
{
	if (ObjC7_CheckHit())
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim_frame_duration, 0x20);
	SETB(d0, r8(a0 + angle));
	SETB(d0, B(d0) + 1);
	w8(a0 + angle, B(d0));
	SETW(d0, W(d0) & 3);
	SETB(d0, r8(byte_3D680 + EXT16(W(d0))));
	w8(a0 + anim, B(d0));
	w8(a0 + prev_anim, 0);
	if (B(d0) != 2)
		return;
	a1 = EXT16(r16(a0 + objoff_38)); /* a1=object */
	w8(a1 + routine_secondary, 4);
	w8(a1 + anim, 2);
}

void loc_3D684(void)
{
	u16 index;

	if (ObjC7_CheckHit())
		return;
	d0 = 0;
	SETB(d0, r8(a0 + anim));
	index = W(d0);
	SETW(d1, r16(off_3D696 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3D6AA(); break;
	case 2: loc_3D702(); break;
	case 4: loc_3D83C(); break;
	default: not_yet_fatal("loc_3D684: anim outside off_3D696");
	}
	/* (unlabelled, unreachable code follows off_3D696 in s2.asm) */
}

void loc_3D6AA(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + prev_anim));
	index = W(d0);
	SETW(d1, r16(off_3D6B8 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3D6C0(); break;
	case 2: loc_3D6CE(); break;
	case 4: loc_3D6C0(); break;
	case 6: loc_3D6E8(); break;
	default: not_yet_fatal("loc_3D6AA: prev_anim outside off_3D6B8");
	}
}

void loc_3D6C0(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
}

void loc_3D6CE(void)
{
	a1 = off_3E40C;
	if (!loc_3E1AA())
		return;
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
	w8(a0 + anim_frame_duration, 0x40);
}

void loc_3D6E8(void)
{
	a1 = off_3E42C;
	if (!loc_3E1AA())
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) - 2);
	w8(a0 + anim_frame_duration, 0x40);
}

void loc_3D702(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + prev_anim));
	index = W(d0);
	SETW(d1, r16(off_3D710 + EXT16(W(d0))));
	switch (index) {
	case 0x0: loc_3D6C0(); break;
	case 0x2: loc_3D720(); break;
	case 0x4: loc_3D744(); break;
	case 0x6: loc_3D6C0(); break;
	case 0x8: loc_3D784(); break;
	case 0xA: loc_3D7B8(); break;
	case 0xC: loc_3D7F0(); break;
	case 0xE: loc_3D82E(); break;
	default:  not_yet_fatal("loc_3D702: prev_anim outside off_3D710");
	}
}

void loc_3D720(void)
{
	a1 = off_3E3D0;
	if (!loc_3E1AA())
		return;
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
	w8(a0 + anim_frame_duration, 0x80);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, (u16)-0x200);
}

void loc_3D744(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0) {
		SETB(d0, r8(Vint_runcount + 3));
		SETB(d0, B(d0) & 0x1F);
		if (B(d0) == 0) {
			d0 = signextendB(SndID_Fire);
			PlaySoundLocal();
		}
		ObjectMove();
		a1 = ObjC7_ChildDeltas;
		ObjC7_PositionChildren();
		return;
	}
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
	w16(a0 + y_vel, 0);
	a2 = ChildObjC7_TargettingSensor;
	LoadChildObject();
	w16(a0 + x_vel, 0);
	w16(a0 + objoff_28, 0);
}

void loc_3D784(void)
{
	SETW(d0, r16(a0 + objoff_28));
	if (W(d0) == 0)
		return;
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
	w16(a0 + x_pos, W(d0));
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
	if (W(d0) < 0x780)
		w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_x_flip));
	loc_3E168();
	w16(a0 + y_vel, 0x800);
	w8(a0 + anim_frame_duration, 0x20);
}

void loc_3D7B8(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0) {
		ObjectMove();
		a1 = ObjC7_ChildDeltas;
		ObjC7_PositionChildren();
		return;
	}
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
	w16(a0 + y_vel, 0);
	w8(Screen_Shaking_Flag, 1);
	w16(DEZ_Shake_Timer, 0x40);
	a1 = EXT16(r16(a0 + objoff_38)); /* a1=object */
	w8(a1 + routine_secondary, 6);
	d0 = signextendB(SndID_Smash);
	PlaySound();
}

void loc_3D7F0(void)
{
	a1 = off_3E30A;
	if (!loc_3E1AA())
		return;
	a1 = ObjC7_ChildDeltas;
	ObjC7_PositionChildren();
	Obj_GetOrientationToPlayer();
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		SETW(d0, W(d0) - 2);
	if (W(d0) == 0) {
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) - 2);
		return;
	}
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
	w8(a0 + anim_frame_duration, 0x60);
	CreateEggmanBombs();
}

void loc_3D82E(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) - 2);
}

void loc_3D83C(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + prev_anim));
	index = W(d0);
	SETW(d1, r16(off_3D84A + EXT16(W(d0))));
	switch (index) {
	case 0x0: loc_3D6C0(); break;
	case 0x2: loc_3D856(); break;
	case 0x4: loc_3D6C0(); break;
	case 0x6: loc_3D89E(); break;
	case 0x8: loc_3D6C0(); break;
	case 0xA: loc_3D8B8(); break;
	default:  not_yet_fatal("loc_3D83C: prev_anim outside off_3D84A");
	}
}

void loc_3D856(void)
{
	w8(a0 + status, r8(a0 + status) | (1 << status_npc_p2_pushing));
	a1 = off_3E2F6;
	if (!loc_3E1AA())
		return;
	Obj_GetOrientationToPlayer();
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
		SETW(d0, W(d0) - 2);
	if (W(d0) == 0) {
		w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
		w8(a0 + anim_frame_duration, 0x40);
		w8(a0 + status, r8(a0 + status) | (1 << status_npc_p2_standing));
		return;
	}
	w8(a0 + prev_anim, 8);
	w8(a0 + anim_frame_duration, 0x20);
	CreateEggmanBombs();
}

void loc_3D89E(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return;
	w8(a0 + prev_anim, r8(a0 + prev_anim) + 2);
	w8(a0 + status, r8(a0 + status) | (1 << status_npc_p1_pushing));
	w8(a0 + anim_frame_duration, 0x40);
}

void loc_3D8B8(void)
{
	a1 = off_3E300;
	if (!loc_3E1AA())
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) - 2);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_p2_pushing));
}

void loc_3D8D2(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + anim));
	index = W(d0);
	SETW(d1, r16(off_3D8E0 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3D8E6(); break;
	case 2: loc_3D922(); break;
	case 4: loc_3D93C(); break;
	default: not_yet_fatal("loc_3D8D2: anim outside off_3D8E0");
	}
}

void loc_3D8E6(void)
{
	Boss_LoadExplosion();
	ObjectMoveAndFall();
	SETW(d0, r16(a0 + y_pos));
	if (W(d0) < 0x15C)
		return;
	w16(a0 + y_pos, 0x15C);
	SETW(d0, r16(a0 + y_vel));
	if ((s16)W(d0) >= 0) {
		SETW(d0, W(d0) >> 2);
		if (W(d0) >= 0x100) {
			SETW(d0, -W(d0));
			w16(a0 + y_vel, W(d0));
			return;
		}
	}
	w8(a0 + anim, r8(a0 + anim) + 2);
	w8(a0 + anim_frame_duration, 0x40);
}

void loc_3D922(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0) {
		Boss_LoadExplosion();
		return;
	}
	w8(a0 + anim, r8(a0 + anim) + 2);
	w8(Control_Locked, 0xFF);
	w16(Camera_Max_X_pos, 0x1000);
}

void loc_3D93C(void)
{
	w16(Ctrl_1_Logical, (button_right_mask << 8) | button_right_mask);
	if (r16(Camera_X_pos) < 0x840)
		return;
	w8(a0 + routine, 0x20);
	w8(a0 + routine_secondary, 0);
	w16(a0 + objoff_2A, 0x20);
	w8(Screen_Shaking_Flag, 1);
	w16(DEZ_Shake_Timer, 0x1000);
	a1 = EXT16(r16(a0 + objoff_36)); /* a1=object */
	DeleteObject2();
}

/* ===========================================================================
 * loc_3D970 */
void ObjC7_SetupEnding(void)
{
	u16 index;

	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) == 0) {
		/* PlaySound ends up being clogged up by the explosion sounds, both in
		 * the queue and sound channels, meaning this is effectively useless. */
		d0 = signextendB(SndID_Rumbling2);
		PlaySound();
		w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	}
	a1 = MainCharacter; /* a1=character */
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + objoff_2A));
	w16(a0 + x_pos, W(d0));
	w16(a0 + y_pos, r16(a1 + y_pos));
	loc_3DFBA();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3D9AC + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3D9B0(); break;
	case 2: loc_3D9D6(); break;
	default: not_yet_fatal("ObjC7_SetupEnding: routine_secondary outside off_3D9AC");
	}
}

void loc_3D9B0(void)
{
	a1 = MainCharacter; /* a1=character */
	if (r16(a1 + x_pos) >= 0xEC0) {
		loc_3D9BE();
		return;
	}
}

void loc_3D9BE(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(Palette_fade_range, 0x3F);
	w8(a0 + anim_frame_duration, 0x16);
	w16(PalCycle_Timer, 0x7FFF);
}

void loc_3D9D6(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if (r8(a0 + anim_frame_duration) != 0) {
		a1 = a0;
		a0 = Normal_palette;
		d0 = 0x3F;
		do {
			Pal_FadeToWhite_UpdateColour();
		} while (dbf(&d0));
		a0 = a1;
		return;
	}
	d0 = 0x0EEE0EEE;
	a1 = Normal_palette;
	d6 = 0x1F;
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d6));

	d0 = signextendB(MusID_FadeOut);
	if (fix.eggrobo_ending_fadeout) {
		PlayMusic();
	} else {
		/* PlaySound ends up being clogged up by the explosion sounds,
		 * preventing the music from fading out as it should. */
		PlaySound();
	}
	w8(Game_Mode, GameModeID_EndingSequence); /* => EndingSequence */
	DeleteObject();
}

/* ===========================================================================
 * Simple body parts */
void ObjC7_Shoulder(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DA34 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DA3C(); break;
	case 2: break; /* return_3DA48 */
	default: not_yet_fatal("ObjC7_Shoulder: routine_secondary outside off_3DA34");
	}
	a1 = byte_3DA38;
	loc_3E282();
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DA3C(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 4);
}

/* loc_3DA4A */
void ObjC7_FrontLowerLeg(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DA62 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DA66(); break;
	case 2: break; /* return_3DA72 */
	default: not_yet_fatal("ObjC7_FrontLowerLeg: routine_secondary outside off_3DA62");
	}
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DA66(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xB);
}

/* loc_3DA74 */
void ObjC7_FrontForearm(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DA96 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DAA0(); break;
	case 2: loc_3DAAC(); break;
	case 4: loc_3DACC(); break;
	case 6: loc_3DB32(); break;
	case 8: loc_3DB5A(); break;
	default: not_yet_fatal("ObjC7_FrontForearm: routine_secondary outside off_3DA96");
	}
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	if (r8(a0 + status) & (1 << status_npc_p2_pushing))
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DAA0(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 6);
}

void loc_3DAAC(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	bool was_set = (r8(a1 + status) & (1 << status_npc_p2_standing)) != 0;
	w8(a1 + status, r8(a1 + status) & ~(1 << status_npc_p2_standing));
	if (!was_set)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x10);
	w16(a0 + objoff_2E, r16(a0 + y_pos));
}

void loc_3DACC(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x20);
		ObjectMove();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x20);
	Obj_GetOrientationToPlayer();
	if ((s16)W(d2) < 0) /* abs.w d2 */
		SETW(d2, -W(d2));
	if (W(d2) >= 0x100)
		SETW(d2, 0xFF);
	SETW(d2, W(d2) & 0xC0);
	SETW(d2, W(d2) >> 5);
	SETW(d2, r16(word_3DB2A + EXT16(W(d2))));
	if (W(d1) == 0)
		SETW(d2, -W(d2));
	w16(a0 + y_vel, W(d2));
	SETW(d2, 0x800);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip)))
		SETW(d2, -W(d2));
	w16(a0 + x_vel, W(d2));
	d0 = signextendB(SndID_SpindashRelease);
	PlaySound();
}

void loc_3DB32(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		ObjectMove();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + x_vel, -r16(a0 + x_vel));
	w16(a0 + objoff_2A, 0x20);
	SETW(d0, r16(a0 + objoff_2E));
	SETW(d0, W(d0) - r16(a0 + y_pos));
	SETW(d0, W(d0) << 3);
	w16(a0 + y_vel, W(d0));
}

void loc_3DB5A(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		ObjectMove();
		return;
	}
	w8(a0 + routine_secondary, 2);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
}

/* loc_3DB74 */
void ObjC7_Arm(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DB8C + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DB90(); break;
	case 2: break; /* return_3DB9C */
	default: not_yet_fatal("ObjC7_Arm: routine_secondary outside off_3DB8C");
	}
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DB90(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 5);
}

/* loc_3DB9E */
void ObjC7_FrontThigh(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DBB6 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DBBA(); break;
	case 2: break; /* return_3DBC6 */
	default: not_yet_fatal("ObjC7_FrontThigh: routine_secondary outside off_3DBB6");
	}
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DBBA(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xA);
}

/* loc_3DBC8 */
void ObjC7_Head(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DBE8 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DBF6(); break;
	case 2: loc_3DC02(); break;
	case 4: loc_3DC1C(); break;
	case 6: loc_3DC2A(); break;
	case 8: loc_3DC46(); break;
	default: not_yet_fatal("ObjC7_Head: routine_secondary outside off_3DBE8");
	}
	a1 = byte_3DBF2;
	loc_3E282();
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DBF6(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0x15);
}

void loc_3DC02(void)
{
	a1 = EXT16(r16(DEZ_Eggman));
	if (!(r8(a1 + status) & (1 << status_npc_p1_standing)))
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x40);
}

void loc_3DC1C(void)
{
	a1 = Ani_objC7_a;
	AnimateSprite();
	DisplaySprite();
}

void loc_3DC2A(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		DisplaySprite();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	w8(a1 + status, r8(a1 + status) | (1 << status_npc_misc));
	DisplaySprite();
}

void loc_3DC46(void)
{
	w8(a0 + collision_property, 0xFF);
	DisplaySprite();
}

/* loc_3DC50 */
void ObjC7_Jet(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DC66 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DC74(); break;
	case 2: loc_3DC80(); break;
	case 4: loc_3DC86(); break;
	case 6: loc_3DC94(); break;
	case 8: loc_3DC80(); break;
	default: not_yet_fatal("ObjC7_Jet: routine_secondary outside off_3DC66");
	}
	a1 = byte_3DC70;
	loc_3E282();
}

void loc_3DC74(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xC);
}

void loc_3DC80(void)
{
	w8(a0 + anim, 3);
	loc_3DC86();
}

void loc_3DC86(void)
{
	a1 = Ani_objC7_b;
	AnimateSprite();
	DisplaySprite();
}

void loc_3DC94(void)
{
	w8(a0 + anim, 1);
	loc_3DC86();
}

/* loc_3DC9C */
void ObjC7_BackLowerLeg(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DCB4 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DCB8(); break;
	case 2: break; /* return_3DCCA */
	default: not_yet_fatal("ObjC7_BackLowerLeg: routine_secondary outside off_3DCB4");
	}
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DCB8(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xB);
	w8(a0 + priority, 5);
}

/* loc_3DCCC */
void ObjC7_BackForearm(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DCE4 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DCEE(); break;
	case 2: loc_3DD00(); break;
	case 4: loc_3DACC(); break;
	case 6: loc_3DB32(); break;
	case 8: loc_3DB5A(); break;
	default: not_yet_fatal("ObjC7_BackForearm: routine_secondary outside off_3DCE4");
	}
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DCEE(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 6);
	w8(a0 + priority, 5);
}

void loc_3DD00(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	bool was_set = (r8(a1 + status) & (1 << status_npc_p1_pushing)) != 0;
	w8(a1 + status, r8(a1 + status) & ~(1 << status_npc_p1_pushing));
	if (!was_set)
		return;
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x10);
	w16(a0 + objoff_2E, r16(a0 + y_pos));
}

/* loc_3DD20 */
void ObjC7_BackThigh(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DD38 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DD3C(); break;
	case 2: break; /* return_3DD4E */
	default: not_yet_fatal("ObjC7_BackThigh: routine_secondary outside off_3DD38");
	}
	if (r8(a0 + id) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void loc_3DD3C(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xA);
	w8(a0 + priority, 5);
}

/* ===========================================================================
 * loc_3DD50 */
void ObjC7_TargettingSensor(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DD5E + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DD64(); break;
	case 2: loc_3DDA6(); break;
	case 4: loc_3DE3C(); break;
	default: not_yet_fatal("ObjC7_TargettingSensor: routine_secondary outside off_3DD5E");
	}
}

void loc_3DD64(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0x10);
	w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
	w8(a0 + priority, 1);
	w16(a0 + objoff_2A, 0xA0);
	a1 = MainCharacter; /* a1=character */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + objoff_30, r16(a1 + x_vel));
	w16(a0 + objoff_32, r16(a1 + y_vel));
	w16(a0 + angle, 0x18);
	DisplaySprite();
}

void loc_3DDA6(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_3DE0A();
		return;
	}
	a1 = a0 + next_object; /* a1=object */
	a2 = a1;
	a1 -= 2;
	w16(a0 + y_vel, r16(a1));
	a1 -= 2;
	w16(a0 + x_vel, r16(a1));

	d6 = 2;
	do {
		a1 -= 4;
		u32 value = r32(a1);
		a2 -= 4;
		w32(a2, value);
	} while (dbf(&d6));

	a2 = MainCharacter; /* a2=character */
	SETW(d0, r16(a2 + x_vel));
	if (W(d0) == 0)
		w16(a0 + x_pos, r16(a2 + x_pos));
	w16(a1, W(d0));
	a1 += 2;
	SETW(d0, r16(a2 + y_vel));
	if (W(d0) == 0)
		w16(a0 + y_pos, r16(a2 + y_pos));
	w16(a1, W(d0));
	a1 += 2;
	ObjectMove();
	a1 = Ani_objC7_c;
	AnimateSprite();
	w8(a0 + angle, r8(a0 + angle) - 1);
	if ((s8)r8(a0 + angle) < 0) {
		w8(a0 + objoff_27, r8(a0 + objoff_27) - 1);
		w8(a0 + angle, r8(a0 + objoff_27));
		d0 = signextendB(SndID_Beep);
		PlaySound();
	}
	DisplaySprite();
}

void loc_3DE0A(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x40);
	w8(a0 + angle, 4);
	a1 = MainCharacter; /* a1=character */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	a2 = ChildObjC7_TargettingLock;
	LoadChildObject();
	w16(a0 + x_vel, 0);
	DisplaySprite();
}

void loc_3DE3C(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_3DE62();
		return;
	}
	a1 = Ani_objC7_c;
	AnimateSprite();
	w8(a0 + angle, r8(a0 + angle) - 1);
	if ((s8)r8(a0 + angle) < 0) {
		w8(a0 + angle, 4);
		d0 = signextendB(SndID_Beep);
		PlaySound();
	}
	DisplaySprite();
}

void loc_3DE62(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	w16(a1 + objoff_28, r16(a0 + x_pos));
	DeleteObject();
}

/* loc_3DE70 */
void ObjC7_TargettingLock(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DE7E + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DE82(); break;
	case 2: loc_3DEA2(); break;
	default: not_yet_fatal("ObjC7_TargettingLock: routine_secondary outside off_3DE7E");
	}
}

void loc_3DE82(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0x14);
	w8(a0 + priority, 1);
	w16(a0 + art_tile, r16(a0 + art_tile) | high_priority);
	w16(a0 + objoff_2A, 4);
	DisplaySprite();
}

void loc_3DEA2(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1) == 0) {
		DeleteObject();
		return;
	}
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (r16(a0 + objoff_2A) == 0) {
		w16(a0 + objoff_2A, 4);
		/* bchg on memory is a byte operation (bit number mod 8) */
		w8(a0 + art_tile, r8(a0 + art_tile) ^ (1 << (palette_bit_0 & 7)));
	}
	DisplaySprite();
}

/* loc_3DEC2 */
void ObjC7_EggmanBomb(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	index = W(d0);
	SETW(d1, r16(off_3DED0 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_3DED8(); break;
	case 2: loc_3DF04(); break;
	case 4: loc_3DF36(); break;
	case 6: loc_3DF80(); break;
	default: not_yet_fatal("ObjC7_EggmanBomb: routine_secondary outside off_3DED0");
	}
}

void loc_3DED8(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xE);
	w8(a0 + collision_flags, col_24x32 | col_hurt);
	w8(a0 + priority, 5);
	w8(a0 + width_pixels, 24 / 2);
	a1 = byte_3DF00;
	loc_3E282();
	DisplaySprite();
}

void loc_3DF04(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + status) & (1 << status_npc_no_balancing)) {
		loc_3DF4C();
		return;
	}
	ObjectMoveAndFall();
	SETW(d0, r16(a0 + y_pos));
	if (W(d0) < 0x170) {
		DisplaySprite();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_pos, 0x170);
	w16(a0 + objoff_2A, 0x40);
	DisplaySprite();
}

void loc_3DF36(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + status) & (1 << status_npc_no_balancing)) {
		loc_3DF4C();
		return;
	}
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_3DF4C();
		return;
	}
	DisplaySprite();
}

void loc_3DF4C(void)
{
	w8(a0 + routine_secondary, 6);
	w32(a0 + mappings, Obj58_MapUnc_2D50A);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_FieryExplosion, 0, 0));
	w8(a0 + priority, 1);
	w8(a0 + anim_frame_duration, 7);
	w8(a0 + mapping_frame, 0);
	SETW(d0, SndID_BossExplosion);
	PlaySound();
	DisplaySprite();
}

void loc_3DF80(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 7);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		if (r8(a0 + mapping_frame) >= 5) {
			w8(a0 + collision_flags, 0);
			if (r8(a0 + mapping_frame) == 7) {
				DeleteObject();
				return;
			}
		}
	}
	DisplaySprite();
}

/* loc_3DFAA */
void ObjC7_FallingPieces(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		DeleteObject();
		return;
	}
	ObjectMoveAndFall();
	DisplaySprite();
}

void loc_3DFBA(void)
{
	if (!AllocateObject())
		return;
	w8(a1 + id, ObjID_BossExplosion); /* load obj */
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	RandomNumber();
	SETW(d1, W(d0));
	d1 = 0;
	SETB(d1, B(d0));
	SETB(d1, B(d1) >> 2);
	SETW(d1, W(d1) - 0x30);
	w16(a1 + x_pos, r16(a1 + x_pos) + W(d1));
	SETW(d0, W(d0) >> 8);
	SETB(d0, B(d0) >> 2);
	SETW(d0, W(d0) - 0x30);
	w16(a1 + y_pos, r16(a1 + y_pos) + W(d0));
}

/* ===========================================================================
 * loc_3DFF8: returns true when the boss was beaten (ObjC7_Beaten pops the
 * caller's return address: the caller returns at once). */
bool ObjC7_CheckHit(void)
{
	if (r8(a0 + collision_property) == 0)
		return ObjC7_Beaten();
	if (r8(a0 + objoff_2A) == 0) {
		if (r8(a0 + collision_flags) == 0)
			goto set_flash;
		a1 = EXT16(r16(a0 + objoff_36)); /* a1=object */
		if (r8(a1 + collision_flags) != 0)
			return false;
		w8(a0 + collision_flags, 0);
		w8(a0 + collision_property, r8(a0 + collision_property) - 1);
		if (r8(a0 + collision_property) == 0)
			return ObjC7_Beaten();
	set_flash:
		w8(a0 + objoff_2A, 60);
		SETW(d0, SndID_BossHit);
		PlaySound();
	}
	ObjC7_Flashing();
	return false;
}

/* loc_3E02E */
void ObjC7_Flashing(void)
{
	a1 = Normal_palette_line2 + 2;
	d0 = 0;
	if (r16(a1) == 0)
		SETW(d0, 0xEEE);
	w16(a1, W(d0));
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if (r8(a0 + objoff_2A) != 0)
		return;
	w16(Normal_palette_line2 + 2, 0);
	w8(a0 + collision_flags, col_64x64);
	a1 = EXT16(r16(a0 + objoff_36)); /* a1=object */
	w8(a1 + collision_flags, col_64x32);
}

/* loc_3E05A: ends with addq.w #4,sp / rts: always returns true */
bool ObjC7_Beaten(void)
{
	d0 = 100;
	AddPoints();
	w8(a0 + anim_frame_duration, 0);
	w8(a0 + routine_secondary, 0xE);
	w8(a0 + status, r8(a0 + status) | (1 << status_npc_no_balancing));
	w8(a0 + anim, 0);
	w8(a0 + collision_flags, 0);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
	ObjC7_RemoveCollision();
	ObjC7_Break();
	a1 = EXT16(r16(a0 + objoff_38)); /* a1=object */
	DeleteObject2();
	return true;
}

/* loc_3E094 */
void ObjC7_Break(void)
{
	a1 = ObjC7_BreakOffsets;
	a2 = ObjC7_BreakSpeeds;
	d0 = 0;
	d6 = ObjC7_BreakOffsets_End - ObjC7_BreakOffsets - 1;
	do {
		SETB(d0, r8(a1));
		a1 += 1;
		a3 = EXT16(r16(a0 + EXT16(W(d0)))); /* a3=object */
		w8(a3 + routine, 0x1E);
		w8(a3 + routine_secondary, 0);
		w16(a3 + objoff_2A, 0x80);
		w16(a3 + x_vel, r16(a2));
		a2 += 2;
		w16(a3 + y_vel, r16(a2));
		a2 += 2;
	} while (dbf(&d6));
}

/* loc_3E0EE */
void ObjC7_InitCollision(void)
{
	a1 = ObjC7_ChildOffsets;
	a2 = ObjC7_ChildCollision;
	d0 = 0;
	d6 = ObjC7_ChildCollision_End - ObjC7_ChildCollision - 1;
	do {
		SETB(d0, r8(a1));
		a1 += 1;
		a3 = EXT16(r16(a0 + EXT16(W(d0)))); /* a3=object */
		w8(a3 + collision_flags, r8(a2));
		a2 += 1;
	} while (dbf(&d6));
}

/* loc_3E11E */
void ObjC7_RemoveCollision(void)
{
	a1 = ObjC7_ChildOffsets;
	d0 = 0;
	d6 = ObjC7_ChildOffsets_End - ObjC7_ChildOffsets - 1;
	do {
		SETB(d0, r8(a1));
		a1 += 1;
		a3 = EXT16(r16(a0 + EXT16(W(d0)))); /* a3=object */
		w8(a3 + collision_flags, 0);
	} while (dbf(&d6));
}

/* loc_3E136 */
void CreateEggmanBombs(void)
{
	a3 = EggmanBomb_InitSpeeds;
	d6 = 1;
	do {
		a2 = ChildObjC7_EggmanBomb;
		LoadChildObject();
		SETW(d0, r16(a3));
		a3 += 2;
		if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
			SETW(d0, -W(d0));
		w16(a1 + x_vel, W(d0));
		w16(a1 + y_vel, r16(a3));
		a3 += 2;
	} while (dbf(&d6));
}

void loc_3E168(void)
{
	SETB(d0, r8(a0 + render_flags));
	SETB(d0, B(d0) & 1);
	d1 = 0;
	a1 = byte_3E19E;
	for (;;) {
		SETB(d1, r8(a1));
		a1 += 1;
		if (B(d1) == 0)
			return; /* return_37A48 */
		a2 = EXT16(r16(a0 + EXT16(W(d1)))); /* a2=object */
		SETB(d2, r8(a2 + render_flags));
		SETB(d2, B(d2) & 0xFE);
		SETB(d2, B(d2) | B(d0));
		w8(a2 + render_flags, B(d2));
		SETB(d2, r8(a2 + status));
		SETB(d2, B(d2) & (u8)~(1 << status_npc_x_flip));
		SETB(d2, B(d2) | B(d0));
		w8(a2 + status, B(d2));
	}
}

/* ===========================================================================
 * Group animation player: a1 = script (dc.l frame table, then frame bytes).
 * Returns true (bne) when the script has finished. */
bool loc_3E1AA(void)
{
	a2 = r32(a1);
	a1 += 4;
	d0 = 0;
	SETB(d0, r8(a0 + anim_frame));
	SETB(d0, r8(a1 + EXT16(W(d0))));
	SETB(d1, B(d0));
	d4 = 0;
	SETW(d1, W(d1) & 0xC0);
	if (W(d1) != 0) {
		if (loc_3E23E())
			return true; /* popped back to our caller with d1 = 1 */
	}
	SETW(d0, W(d0) + W(d0));
	a2 += EXT16(r16(a2 + EXT16(W(d0))));
	SETB(d0, r8(a2));
	a2 += 1;
	SETB(d3, r8(a2));
	a2 += 1;
	SETB(d2, r8(a0 + objoff_1F));
	SETB(d2, B(d2) + 1);
	if (B(d2) >= B(d3)) {
		w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
		d2 = 0;
	}
	w8(a0 + objoff_1F, B(d2));
	d5 = 0;

	do {
		SETB(d5, r8(a2));
		a2 += 1;
		a3 = EXT16(r16(a0 + EXT16(W(d5)))); /* a3=object */
		if (W(d5) == 0)
			a3 = a0;
		d2 = r32(a3 + x_pos);
		SETB(d1, r8(a2));
		a2 += 1;
		SETW(d1, EXT8(B(d1)));
		SETW(d1, W(d1) << 4);
		if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
			SETW(d1, -W(d1));
		if (W(d4) != 0)
			SETW(d1, -W(d1));
		d1 = EXT16(W(d1));
		d1 <<= 8;
		d2 += d1;
		w32(a3 + x_pos, d2);
		d3 = r32(a3 + y_pos);
		SETB(d1, r8(a2));
		a2 += 1;
		SETW(d1, EXT8(B(d1)));
		SETW(d1, W(d1) << 4);
		if (W(d4) != 0)
			SETW(d1, -W(d1));
		d1 = EXT16(W(d1));
		d1 <<= 8;
		d3 += d1;
		w32(a3 + y_pos, d3);
	} while (dbf(&d0));

	d1 = 0;
	return false;
}

void loc_3E236(void)
{
	w8(a0 + anim_frame, 0);
	d1 = 1;
	/* return_3E23C */
}

/* Script command byte (bits 6-7 of d0 set). Returns true when it popped
 * loc_3E1AA's frame (loc_3E27E). */
bool loc_3E23E(void)
{
	u16 index;

	SETB(d0, B(d0) & 0x3F);
	SETB(d1, (u8)(B(d1) << 3 | B(d1) >> 5)); /* rol.b #3,d1 */
	index = W(d1);
	SETW(d1, r16(off_3E24C - 2 + EXT16(W(d1))));
	switch (index) {
	case 2: return loc_3E252();
	case 4: loc_3E27A(); return false;
	case 6: return loc_3E27E();
	default: not_yet_fatal("loc_3E23E: command outside off_3E24C"); return false;
	}
}

bool loc_3E252(void)
{
	if (r8(a0 + objoff_1F) != 0)
		return false; /* return_3E23C */
	SETB(d1, r8(a0 + anim_frame));
	SETB(d1, B(d1) + 1);
	SETB(d0, r8(a1 + EXT16(W(d1))));
	PlaySound(); /* sound id most likely came from off_3E40C or off_3E42C */
	SETB(d1, B(d1) + 1);
	w8(a0 + anim_frame, B(d1));
	SETB(d0, r8(a1 + EXT16(W(d1))));
	SETB(d1, B(d0));
	SETB(d1, B(d1) & 0xC0);
	if (B(d1) != 0)
		return loc_3E23E();
	return false;
}

void loc_3E27A(void)
{
	d4 = 1;
}

/* addq.w #4,sp / bra.s loc_3E236 */
bool loc_3E27E(void)
{
	loc_3E236();
	return true;
}

/* Position this part relative to its parent: a1 = dc.w dx, dy */
void loc_3E282(void)
{
	a2 = EXT16(r16(a0 + objoff_2C)); /* a2=object */
	SETW(d0, r16(a2 + x_pos));
	SETW(d1, r16(a1));
	a1 += 2;
	if (r8(a2 + render_flags) & (1 << render_flags_x_flip))
		SETW(d1, -W(d1));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + x_pos, W(d0));
	SETW(d0, r16(a2 + y_pos));
	SETW(d0, W(d0) + r16(a1));
	a1 += 2;
	w16(a0 + y_pos, W(d0));
}

/* loc_3E2A8 */
void ObjC7_PositionChildren(void)
{
	d0 = 0;
	d6 = 0;

	SETB(d6, r8(a1));
	a1 += 1;
	do {
		SETB(d0, r8(a1));
		a1 += 1;
		a2 = EXT16(r16(a0 + EXT16(W(d0)))); /* a2=object */
		SETW(d1, r16(a0 + x_pos));
		SETB(d2, r8(a1));
		a1 += 1;
		SETW(d2, EXT8(B(d2)));
		if (r8(a0 + render_flags) & (1 << render_flags_x_flip))
			SETW(d2, -W(d2));
		SETW(d1, W(d1) + W(d2));
		w16(a2 + x_pos, W(d1));
		SETW(d1, r16(a0 + y_pos));
		SETB(d2, r8(a1));
		a1 += 1;
		SETW(d2, EXT8(B(d2)));
		SETW(d1, W(d1) + W(d2));
		w16(a2 + y_pos, W(d1));
	} while (dbf(&d6));
}

/* ----------------------------------------------------------------------------
 * Object 8A - Sonic Team Presents/Credits (leftover from S1) (seemingly unused)
 * ----------------------------------------------------------------------------
 * Sprite_3EAC8: (screen-space obj) */
void Obj8A(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj8A_Index + EXT16(W(d0))));
	switch (index) {
	case 0: Obj8A_Init(); break;
	case 2: Obj8A_Display(); break;
	default: not_yet_fatal("Obj8A: routine outside Obj8A_Index");
	}
}

/* loc_3EADA: */
void Obj8A_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + x_pixel, spriteScreenPositionXCentered(0));
	w16(a0 + y_pixel, spriteScreenPositionYCentered(0));
	w32(a0 + mappings, Obj8A_MapUnc_3EB4E);
	w16(a0 + art_tile, make_art_tile(0x05A0, 0, 0));
	Adjust2PArtPointer();
	SETW(d0, r16(Ending_demo_number));
	w8(a0 + mapping_frame, B(d0));
	w8(a0 + render_flags, 0);
	w8(a0 + priority, 0);
	if (r8(Game_Mode) != GameModeID_TitleScreen) { /* title screen?? */
		Obj8A_Display(); /* if not, branch */
		return;
	}
	w16(a0 + art_tile, make_art_tile(0x0300, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + mapping_frame, 0xA);
	if (r8(S1_hidden_credits_flag) == 0) {
		Obj8A_Display();
		return;
	}
	if (r8(Ctrl_1_Held) != (button_down_mask | button_B_mask | button_C_mask | button_A_mask)) {
		Obj8A_Display();
		return;
	}
	w16(Target_palette_line3, 0xEEE);
	w16(Target_palette_line3 + 2, 0x880);
	DeleteObject();
}

/* JmpTo46_DisplaySprite */
void Obj8A_Display(void)
{
	DisplaySprite();
}
