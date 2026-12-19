/*
 * Object AF - Mecha Sonic / Silver Sonic from DEZ
 * (also handles Eggman's remote-control window).
 * s2.asm: ObjAF (Sprite_3972C) and every routine up to loc_39D82
 * (ObjAF_Init .. loc_39CA0, loc_39CAE, loc_39CF0, loc_39D1C, loc_39D24,
 * loc_39D4A, loc_39D60, loc_39D72, loc_39D82).
 */
#include "s2.h"

/* FIX: silver_sonic_music - after the Silver Sonic fight the level music is read as a byte from Level_Music (a word), so it plays sound 0 and the Death Egg music never resumes */

/* moveq #signextendB(id),d0 */
#define signextendB(v) ((u32)(s32)(s8)(v))

/* bset/bclr/bchg #n,offset(aN): byte operations on memory */
static void bset_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) | (1u << (n & 7)))); }
static void bchg_mem(u32 addr, unsigned n) { w8(addr, (u8)(r8(addr) ^ (1u << (n & 7)))); }
static bool bclr_mem(u32 addr, unsigned n)
{
	bool was_set = (r8(addr) >> (n & 7)) & 1;
	w8(addr, (u8)(r8(addr) & ~(1u << (n & 7))));
	return was_set;
}
#define BTST(v, n) (((v) >> (n)) & 1)

/* subq.b #1,objoff_2A(a0) ; result as a signed byte (for bmi / beq) */
static s8 dec_2A(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	return (s8)r8(a0 + objoff_2A);
}

void ObjAF(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_3973A: ObjAF_Index */
	SETW(d1, r16(ObjAF_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: ObjAF_Init(); break;
	case 0x02: loc_397AC(); break;
	case 0x04: loc_397E6(); break;
	case 0x06: loc_397FE(); break;
	case 0x08: loc_3984A(); break;
	case 0x0A: loc_398C0(); break;
	case 0x0C: loc_39B92(); break;
	case 0x0E: loc_39BBA(); break;
	case 0x10: loc_39BCC(); break;
	case 0x12: loc_39BE2(); break;
	case 0x14: loc_39BEA(); break;
	case 0x16: loc_39C02(); break;
	case 0x18: loc_39C0A(); break;
	case 0x1A: loc_39C12(); break;
	case 0x1C: loc_39C2A(); break;
	case 0x1E: loc_39C42(); break;
	case 0x20: loc_39C50(); break;
	case 0x22: loc_39CA0(); break;
	default: not_yet_fatal("ObjAF: routine outside ObjAF_Index");
	}
}

/* loc_3975E: */
void ObjAF_Init(void)
{
	LoadSubObject();
	w8(a0 + y_radius, 54 / 2);
	w8(a0 + x_radius, 32 / 2);
	w8(a0 + collision_flags, col_none);
	w8(a0 + collision_property, 8);
	a2 = ChildObject_39DC2;
	LoadChildObject();
	w8(a1 + routine, 0xE);
	a2 = ChildObject_39DC6;
	LoadChildObject();
	w8(a1 + routine, 0x14);
	a2 = ChildObject_39DCA;
	LoadChildObject();
	w8(a1 + routine, 0x1A);
}

void loc_397AC(void)
{
	SETW(d0, r16(Camera_X_pos));
	if (W(d0) >= 0x224) {
		loc_397BA();
		return;
	}
	DisplaySprite();
}

void loc_397BA(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_2A, 60);
	w16(a0 + y_vel, 0x100);
	SETW(d0, 0x224);
	w16(Camera_Min_X_pos, W(d0));
	w16(Camera_Max_X_pos, W(d0));
	w8(Current_Boss_ID, 9);
	d0 = signextendB(MusID_FadeOut);
	PlaySound();
	DisplaySprite();
}

void loc_397E6(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if ((s16)r16(a0 + objoff_2A) < 0) {
		loc_397F0();
		return;
	}
	DisplaySprite();
}

void loc_397F0(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d0 = signextendB(MusID_Boss);
	PlayMusic();
	DisplaySprite();
}

void loc_397FE(void)
{
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) == 0) {
		d0 = signextendB(SndID_Fire);
		PlaySound();
	}
	/* loc_3980E: */
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0) {
		loc_39830();
		return;
	}
	ObjectMove();
	d0 = 0;
	d1 = 0;
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	Obj_AlignChildXY();
	loc_39D4A();
	DisplaySprite();
}

void loc_39830(void)
{
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + y_vel, 0);
	w8(a0 + collision_flags, col_24x24);
	bset_mem(a0 + status, status_npc_y_flip);
	loc_399D6();
}

void loc_3984A(void)
{
	loc_39CAE();
	loc_39D1C();
	if (dec_2A() == 0) {
		loc_39886();
		return;
	}
	if (r8(a0 + objoff_2A) == 0x32) {
		d0 = signextendB(SndID_MechaSonicBuzz);
		PlaySound();
		DisplaySprite();
	}
	/* loc_3986A: */
	ObjCheckFloorDist();
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	a1 = off_39DE2;
	AnimateSprite_Checked();
	loc_39D4A();
	DisplaySprite();
}

void loc_39886(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2F));
	SETB(d0, B(d0) & 0xF);
	w8(a0 + routine_secondary, r8(byte_398B0 + EXT16(W(d0))));
	w8(a0 + objoff_2F, r8(a0 + objoff_2F) + 1);
	w8(a0 + objoff_2E, 0);
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object */
	w8(a1 + routine, 0x16);
	DisplaySprite();
}

void loc_398C0(void)
{
	loc_39CAE();
	loc_39D1C();
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	/* off_398F2 */
	SETW(d1, r16(off_398F2 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: loc_3991E(); break;
	case 0x02: loc_39946(); break;
	case 0x04: loc_39976(); break;
	case 0x06: loc_39A0A(); break;
	case 0x08: loc_39A1C(); break;
	case 0x0A: loc_39A44(); break;
	case 0x0C: loc_39A68(); break;
	case 0x0E: loc_39A96(); break;
	case 0x10: loc_39A0A(); break;
	case 0x12: loc_39A1C(); break;
	case 0x14: loc_39AAA(); break;
	case 0x16: loc_39ACE(); break;
	case 0x18: loc_39AF4(); break;
	case 0x1A: loc_39B28(); break;
	case 0x1C: loc_39A96(); break;
	case 0x1E: loc_39A0A(); break;
	case 0x20: loc_39A1C(); break;
	case 0x22: loc_39AAA(); break;
	case 0x24: loc_39ACE(); break;
	case 0x26: loc_39B44(); break;
	case 0x28: loc_39B28(); break;
	case 0x2A: loc_39A96(); break;
	default: not_yet_fatal("ObjAF: routine_secondary outside off_398F2");
	}
	d0 = 0;
	d1 = 0;
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	Obj_AlignChildXY();
	loc_39D4A();
	Obj_AlignChildXY();
	ObjectMove();
	DisplaySprite();
}

void loc_3991E(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 3);
	w8(a0 + objoff_2C, 2);
	loc_3992E();
}

void loc_3992E(void)
{
	w8(a0 + objoff_2A, 0x20);
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	w8(a1 + routine, 0x10);
	w8(a1 + anim, 1);
}

void loc_39946(void)
{
	if (dec_2A() < 0)
		loc_3994E();
}

void loc_3994E(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2A, 0x40);
	w8(a0 + anim, 1);
	SETW(d0, 0x800);
	loc_39D60();
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	w8(a1 + anim, 2);
	d0 = signextendB(SndID_SpindashRelease);
	PlaySound();
}

void loc_39976(void)
{
	if (dec_2A() < 0) {
		loc_399C2();
		return;
	}
	if (r8(a0 + objoff_2A) == 0x20) {
		w8(a0 + anim, 2);
		a1 = EXT16(r16(a0 + parent)); /* a1=object */
		w8(a1 + routine, 0x12);
	}
	/* loc_39994: */
	loc_39D72();
	a1 = off_39DE2;
	AnimateSprite_Checked();
	if (r8(a0 + anim) != 2)
		return;
	if (r8(a0 + anim_frame) != 2)
		return;
	if (r8(a0 + anim_frame_duration) != 3)
		return;
	bchg_mem(a0 + render_flags, render_flags_x_flip);
	/* return_399C0: */
}

void loc_399C2(void)
{
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) - 1);
	if (r8(a0 + objoff_2C) == 0) {
		loc_399D6();
		return;
	}
	w8(a0 + routine_secondary, 2);
	w16(a0 + x_vel, 0);
	loc_3992E();
}

void loc_399D6(void)
{
	w8(a0 + routine, 8);
	w8(a0 + anim, 0);
	w8(a0 + objoff_2A, 0x64);
	w16(a0 + x_vel, 0);
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	w8(a1 + routine, 0x12);
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object */
	w8(a1 + routine, 0x18);
	d0 = signextendB(SndID_MechaSonicBuzz);
	PlaySound();
	DisplaySprite();
}

void loc_39A0A(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 3);
	w8(a0 + anim, 3);
}

void loc_39A1C(void)
{
	a1 = off_39DE2;
	if (AnimateSprite_Checked())
		loc_39A2A();
}

void loc_39A2A(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2A, 0x20);
	w8(a0 + anim, 4);
	d0 = signextendB(SndID_LaserBeam);
	PlaySound();
	DisplaySprite();
}

void loc_39A44(void)
{
	if (dec_2A() < 0) {
		loc_39A56();
		return;
	}
	a1 = off_39DE2;
	AnimateSprite_Checked();
}

void loc_39A56(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2A, 0x40);
	SETW(d0, 0x800);
	loc_39D60();
}

void loc_39A68(void)
{
	if (dec_2A() < 0) {
		loc_39A7C();
		return;
	}
	loc_39D72();
	a1 = off_39DE2;
	AnimateSprite_Checked();
}

void loc_39A7C(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 5);
	bchg_mem(a0 + render_flags, render_flags_x_flip);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, 0);
}

void loc_39A96(void)
{
	a1 = off_39DE2;
	if (AnimateSprite_Checked()) {
		/* BranchTo_loc_399D6 */
		loc_399D6();
	}
}

void loc_39AAA(void)
{
	if (dec_2A() < 0) {
		loc_39ABC();
		return;
	}
	a1 = off_39DE2;
	AnimateSprite_Checked();
}

void loc_39ABC(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2A, 0x40);
	SETW(d0, 0x400);
	loc_39D60();
}

void loc_39ACE(void)
{
	dec_2A();
	if (r8(a0 + objoff_2A) == 60)
		loc_39AE8();
	/* loc_39ADE: */
	a1 = off_39DE2;
	AnimateSprite_Checked();
}

void loc_39AE8(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_vel, (u16)-0x600);
}

void loc_39AF4(void)
{
	if (dec_2A() < 0) {
		loc_39A7C();
		return;
	}
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0)
		loc_39B1A();
	/* loc_39B0A: */
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	a1 = off_39DE2;
	AnimateSprite_Checked();
}

void loc_39B1A(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + y_vel, 0);
}

void loc_39B28(void)
{
	if (dec_2A() < 0) {
		loc_39A7C();
		return;
	}
	ObjCheckFloorDist();
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	a1 = off_39DE2;
	AnimateSprite_Checked();
}

void loc_39B44(void)
{
	if (dec_2A() < 0) {
		loc_39A7C();
		return;
	}
	if (r8(a0 + objoff_2E) == 0 && (s16)r16(a0 + y_vel) >= 0) {
		w8(a0 + objoff_2E, 0xFF);
		loc_39D82();
		d0 = signextendB(SndID_SpikeSwitch);
		PlaySound();
	}
	/* loc_39B66: */
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0)
		loc_39B84();
	/* loc_39B74: */
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);
	a1 = off_39DE2;
	AnimateSprite_Checked();
}

void loc_39B84(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + y_vel, 0);
}

void loc_39B92(void)
{
	w8(a0 + collision_flags, 0);
	w16(a0 + objoff_32, r16(a0 + objoff_32) - 1);
	if ((s16)r16(a0 + objoff_32) < 0) {
		loc_39BA4();
		return;
	}
	Boss_LoadExplosion();
	DisplaySprite();
}

void loc_39BA4(void)
{
	w16(Camera_Max_X_pos, 0x1000);
	w8(Dynamic_Resize_Routine, r8(Dynamic_Resize_Routine) + 2);
	if (fix.silver_sonic_music) {
		SETW(d0, r16(Level_Music));
	} else {
		/* 'Level_Music' is a word long, not a byte.
		 * All this does is try to play Sound 0, which doesn't do anything.
		 * This causes the Death Egg Music music to not resume after the
		 * Silver Sonic fight. */
		SETB(d0, r8(Level_Music));
	}
	PlayMusic();
	DeleteObject();
}

void loc_39BBA(void)
{
	LoadSubObject();
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + collision_flags, col_none);
}

void loc_39BCC(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	InheritParentXYFlip();
	a1 = off_39E30;
	AnimateSprite_Checked();
	DisplaySprite();
}

void loc_39BE2(void)
{
	w8(a0 + render_flags, r8(a0 + render_flags) & (~(1 << render_flags_on_screen) & 0xFF));
}

void loc_39BEA(void)
{
	LoadSubObject();
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + mapping_frame, 0xB);
	w8(a0 + priority, 3);
}

void loc_39C02(void)
{
	w8(a0 + collision_flags, col_none);
}

void loc_39C0A(void)
{
	w8(a0 + collision_flags, col_8x8 | col_hurt);
}

void loc_39C12(void)
{
	LoadSubObject();
	w8(a0 + mapping_frame, 4);
	w16(a0 + x_pos, 0x2C0);
	w16(a0 + y_pos, 0x139);
}

void loc_39C2A(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (bclr_mem(a1 + status, status_npc_y_flip)) {
		/* loc_39C3A: */
		w8(a0 + routine, r8(a0 + routine) + 2);
		DisplaySprite();
		return;
	}
	DisplaySprite();
}

void loc_39C42(void)
{
	a1 = Ani_objAF_c;
	AnimateSprite();
	DisplaySprite();
}

void loc_39C50(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	a2 = MainCharacter; /* a2=character */
	if (BTST(r8(a1 + status), status_npc_misc)) {
		loc_39C92();
		return;
	}
	w8(a0 + anim, 2);
	if (r8(a2 + routine) == 4) {
		w8(a0 + anim, 3);
	} else {
		/* loc_39C78: */
		if (r8(a1 + collision_flags) == 0)
			w8(a0 + anim, 4);
	}
	/* loc_39C84: */
	a1 = Ani_objAF_c;
	AnimateSprite();
	DisplaySprite();
}

void loc_39C92(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + anim, 1);
	DisplaySprite();
}

void loc_39CA0(void)
{
	a1 = Ani_objAF_c;
	AnimateSprite();
	MarkObjGone();
}

void loc_39CAE(void)
{
	if (r8(a0 + collision_property) == 0) {
		loc_39CF0();
		return;
	}
	if (r8(a0 + collision_flags) != 0)
		return;
	if (r8(a0 + objoff_30) == 0) {
		w8(a0 + objoff_30, 0x20);
		SETW(d0, SndID_BossHit);
		PlaySound();
	}
	/* loc_39CD0: */
	a1 = Normal_palette_line2 + 2;
	d0 = 0;
	if (r16(a1) == 0)
		SETW(d0, 0xEEE);
	/* loc_39CDE: */
	w16(a1, W(d0));
	w8(a0 + objoff_30, r8(a0 + objoff_30) - 1);
	if (r8(a0 + objoff_30) != 0)
		return;
	w16(Normal_palette_line2 + 2, 0);
	loc_39D24();
	/* return_39CEE: */
}

void loc_39CF0(void)
{
	d0 = 100;
	AddPoints();
	w16(a0 + objoff_32, 0xFF);
	w8(a0 + routine, 0xC);
	w8(a0 + collision_flags, 0);
	bset_mem(a0 + status, status_npc_misc);
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object */
	DeleteObject2();
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	DeleteObject2();
}

void loc_39D1C(void)
{
	if (r8(a0 + collision_flags) == 0)
		return; /* return_37A48 */
	loc_39D24();
}

void loc_39D24(void)
{
	SETB(d0, r8(a0 + mapping_frame));
	if (B(d0) == 6 || B(d0) == 7 || B(d0) == 8) {
		/* loc_39D42: */
		w8(a0 + collision_flags, col_24x24 | col_hurt);
		return;
	}
	w8(a0 + collision_flags, col_24x24);
}

void loc_39D4A(void)
{
	d0 = 0xC;
	d1 = (u32)-0xC;
	if (BTST(r8(a0 + render_flags), render_flags_x_flip))
		SETW(d0, -W(d0));
	/* loc_39D58: */
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object */
	Obj_AlignChildXY();
}

void loc_39D60(void)
{
	if (r8(a0 + objoff_2D) == 0)
		SETW(d0, -W(d0));
	/* loc_39D68: */
	w8(a0 + objoff_2D, ~r8(a0 + objoff_2D));
	w16(a0 + x_vel, W(d0));
}

void loc_39D72(void)
{
	d0 = 0x20;
	if ((s16)r16(a0 + x_vel) >= 0)
		SETW(d0, -W(d0));
	/* loc_39D7C: */
	w16(a0 + x_vel, r16(a0 + x_vel) + W(d0));
}

void loc_39D82(void)
{
	SETB(d2, 0x4A);
	d6 = byte_39D92_counter;
	a2 = byte_39D92;
	Obj_CreateProjectiles();
}
