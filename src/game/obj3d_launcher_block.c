/*
 * Object 3D - Block thingy in OOZ that launches you into the round ball things.
 * s2.asm: Obj3D (Sprite_24DD0) .. Obj3D_MoveCharacter.
 */
#include "s2.h"

static void Obj3D_Init(void);
static void Obj3D_Main(void);
static void loc_24EB2(void);
static void loc_24EB8(void);
static void loc_24ED4(void);
static void loc_24F04(void);
static void Obj3D_Fragment(void);
static void Obj3D_InvisibleLauncher(void);
static void loc_24F74(void);
static void loc_24F84(void);
static void loc_25036(void);
static void Obj3D_MoveCharacter(void);

/* Sprite_24DD0: */
void Obj3D(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj3D_Index + EXT16(W(d0))));
	/* off_24DDE: */
	switch (W(d0)) {
	case 0: Obj3D_Init(); break;
	case 2: Obj3D_Main(); break;
	case 4: Obj3D_Fragment(); break;
	case 6: Obj3D_InvisibleLauncher(); break;
	default: not_yet_fatal("Obj3D: routine outside Obj3D_Index");
	}
}

/* loc_24DE6: */
static void Obj3D_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj3D_MapUnc_250BA);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_StripedBlocksVert, 3, 0));
	if (r8(a0 + subtype) != 0) {
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_StripedBlocksHoriz, 3, 0));
		w8(a0 + mapping_frame, 2);
	}
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + status, r8(a0 + status) | 1 << status_npc_no_balancing);
	w8(a0 + priority, 4);
	Obj3D_Main();
}

/* loc_24E26: */
static void Obj3D_Main(void)
{
	w8(a0 + objoff_32, r8(MainCharacter + anim));
	w8(a0 + objoff_33, r8(Sidekick + anim));
	w16(a0 + objoff_34, r16(MainCharacter + y_vel));
	w16(a0 + objoff_36, r16(Sidekick + y_vel));
	SETW(d1, 0x1B);
	SETW(d2, 0x10);
	SETW(d3, 0x11);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		goto BranchTo_JmpTo13_MarkObjGone;

	/* loc_24E60: */
	if (B(d0) == standing_mask) {
		if (r8(a0 + objoff_32) != AniIDSonAni_Roll) {
			if (r8(a0 + objoff_33) != AniIDSonAni_Roll)
				goto BranchTo_JmpTo13_MarkObjGone;
		}
		/* loc_24E76: */
		a1 = MainCharacter; /* a1=character */
		SETB(d0, r8(a0 + objoff_32));
		SETW(d1, r16(a0 + objoff_34));
		loc_24EB2();
		a1 = Sidekick; /* a1=character */
		SETB(d0, r8(a0 + objoff_33));
		SETW(d1, r16(a0 + objoff_36));
		loc_24EB2();
		loc_24F04();
		return;
	}

	/* loc_24E96: */
	SETB(d1, B(d0));
	SETB(d1, B(d1) & p1_standing);
	if (B(d1) != 0) {
		if (r8(a0 + objoff_32) != AniIDSonAni_Roll)
			goto BranchTo_JmpTo13_MarkObjGone;
		a1 = MainCharacter; /* a1=character */
		SETW(d1, r16(a0 + objoff_34));
		loc_24EB8();
		loc_24F04();
		return;
	}

	/* loc_24EE8: */
	SETB(d0, B(d0) & p2_standing);
	if (B(d0) == 0)
		goto BranchTo_JmpTo13_MarkObjGone;
	if (r8(a0 + objoff_33) != AniIDSonAni_Roll)
		goto BranchTo_JmpTo13_MarkObjGone;
	a1 = Sidekick; /* a1=character */
	SETW(d1, r16(a0 + objoff_36));
	loc_24EB8();
	loc_24F04();
	return;

BranchTo_JmpTo13_MarkObjGone:
	MarkObjGone();
}

static void loc_24EB2(void)
{
	if (B(d0) != AniIDSonAni_Roll) {
		loc_24ED4();
		return;
	}
	loc_24EB8();
}

static void loc_24EB8(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	w16(a1 + y_vel, W(d1));
	loc_24ED4();
}

static void loc_24ED4(void)
{
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + routine, 2);
}

static void loc_24F04(void)
{
	w8(a0 + status, r8(a0 + status) & (u8)~standing_mask);
	if (AllocateObjectAfterCurrent()) {
		d0 = 0;
		SETW(d1, bytesToLcnt(objoff_2C)); /* Copy everything up until 'objoff_2C', which is where the sub-object's own scratch RAM begins. */
		/* loc_24F16: */
		do {
			w32(a1 + EXT16(W(d0)), r32(a0 + EXT16(W(d0))));
			SETW(d0, W(d0) + 4);
		} while (dbf(&d1));
		/* objoff_2C&3 is 0: no trailing word */
		w8(a1 + routine, 6);
	}

	/* loc_24F28: */
	a4 = word_2507A;
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	d1 = 0xF;
	SETW(d2, 0x18);
	BreakObjectToPieces();
	Obj3D_Fragment();
}

/* loc_24F3C: */
static void Obj3D_Fragment(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo26_DeleteObject */
		return;
	}
	DisplaySprite(); /* JmpTo14_DisplaySprite */
}

/* loc_24F52: */
static void Obj3D_InvisibleLauncher(void)
{
	a1 = MainCharacter; /* a1=character */
	a4 = a0 + objoff_2C;
	loc_24F74();
	a1 = Sidekick; /* a1=character */
	a4 = a0 + objoff_36;
	loc_24F74();
	SETB(d0, r8(a0 + objoff_2C));
	SETB(d0, B(d0) + r8(a0 + objoff_36));
	if (B(d0) == 0)
		MarkObjGone3(); /* JmpTo3_MarkObjGone3 */
}

static void loc_24F74(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a4));
	index = W(d0);
	SETW(d0, r16(off_24F80 + EXT16(W(d0))));
	switch (index) {
	case 0: loc_24F84(); break;
	case 2: loc_25036(); break;
	default: not_yet_fatal("Obj3D: state outside off_24F80");
	}
}

static void loc_24F84(void)
{
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) >= 0x20)
		return; /* return_25034 */
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	if (r8(a0 + subtype) != 0)
		SETW(d1, W(d1) + 0x10);

	/* loc_24FAA: */
	if (W(d1) >= 0x10)
		return;
	if (a1 == EXT16((u16)Sidekick)) {
		if (r16(Tails_CPU_routine) == 4) /* TailsCPU_Flying */
			return;
	}

	/* loc_24FC2: */
	w8(a4, r8(a4) + 2);
	w8(a1 + obj_control, 0x81);
	w8(a1 + anim, AniIDSonAni_Roll);
	w16(a1 + inertia, 0x800);
	if (r8(a0 + subtype) != 0) {
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + x_vel, 0);
		w16(a1 + y_vel, (u16)-0x800);
	} else {
		/* loc_24FF0: */
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + x_vel, 0x800);
		w16(a1 + y_vel, 0);
	}

	/* loc_25002: */
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_p1_pushing));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_on_object);
	SETW(d0, (u16)a0);
	SETW(d0, W(d0) - (u16)Object_RAM);
	SETW(d0, W(d0) >> object_size_bits);
	SETW(d0, W(d0) & 0x7F);
	w8(a1 + interact, B(d0));
	SETW(d0, SndID_Roll);
	PlaySound();
}

static void loc_25036(void)
{
	if (r8(a1 + render_flags) & (1 << render_flags_on_screen)) {
		Obj3D_MoveCharacter();
		return;
	}
	w8(a1 + obj_control, 0);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a4, 0);
}

/* update the position of Sonic/Tails from the block thing to the launcher
 * loc_25054: */
static void Obj3D_MoveCharacter(void)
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
