/*
 * Object 2C - Sprite that makes leaves fly off when you hit it from ARZ.
 * s2.asm: Obj2C (Sprite_26104) .. Obj2C_Leaf.
 */
#include "s2.h"

/* FIX: leaves_render_flags - ARZ's invisible leaf generators become visible while the player is dying */
/* FIX: leaves_debug_display - ARZ's leaf generators are not displayed in Debug Mode */
/* FIX: leaves_angle - Leaf generators write the leaf's starting angle to themselves instead of to the leaf */

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* Sprite_26104: */
void Obj2C(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj2C_Index + EXT16(W(d0))));
	/* off_26112: Obj2C_Index */
	switch (W(d0)) {
	case 0: Obj2C_Init(); break;
	case 2: Obj2C_Main(); break;
	case 4: Obj2C_Leaf(); break;
	default: not_yet_fatal("Obj2C: routine outside Obj2C_Index");
	}
}

/* loc_2611C: */
void Obj2C_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	w8(a0 + collision_flags, r8(Obj2C_CollisionFlags + EXT16(W(d0))));
	w32(a0 + mappings, Obj31_MapUnc_20E74);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Powerups, 0, 1));
	if (fix.leaves_render_flags) {
		w8(a0 + render_flags, 1 << render_flags_level_fg);
	} else {
		/* The high bit of 'render_flags' should not be set here: this causes
		 * this object to become visible when the player dies, because of how
		 * 'RunObjectsWhenPlayerIsDead' works. */
		w8(a0 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
	}
	w8(a0 + width_pixels, 256 / 2);
	w8(a0 + priority, 4);
	w8(a0 + mapping_frame, r8(a0 + subtype));
	Obj2C_Main();
}

/* loc_26152: */
void Obj2C_Main(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo29_DeleteObject */
		return;
	}
	if (fix.leaves_debug_display) {
		/* This object never actually displays itself, even in Debug Mode.
		 * This code exists in Beta 8. */
		if (r16(Debug_placement_mode) != 0)
			DisplaySprite();
	}
	SETB(d0, r8(a0 + collision_property));
	if (B(d0) == 0) {
		loc_261C2();
		return;
	}
	SETW(d0, r16(a0 + objoff_2E));
	if (W(d0) != 0) {
		SETB(d0, B(d0) + r8(Level_frame_counter + 1));
		SETW(d0, W(d0) & 0xF);
		if (W(d0) != 0)
			goto loc_26198;
	}
	a2 = MainCharacter; /* a2=character */
	{
		u8 old = r8(a0 + collision_property);
		w8(a0 + collision_property, old & ~1);
		if (!(old & 1))
			goto Obj2C_RemoveCollision;
	}
	Obj2C_CreateLeaves();
	if (r16(a0 + objoff_2E) != 0)
		goto Obj2C_RemoveCollision;
	w16(a0 + objoff_2E, r16(Level_frame_counter));
	goto Obj2C_RemoveCollision;

loc_26198:
	SETW(d0, W(d0) + 8);
	SETW(d0, W(d0) & 0xF);
	if (W(d0) != 0)
		goto Obj2C_RemoveCollision;
	a2 = Sidekick; /* a2=character */
	{
		u8 old = r8(a0 + collision_property);
		w8(a0 + collision_property, old & ~2);
		if (!(old & 2))
			goto Obj2C_RemoveCollision;
	}
	Obj2C_CreateLeaves();
	if (r16(a0 + objoff_2E) != 0)
		goto Obj2C_RemoveCollision;
	w16(a0 + objoff_2E, r16(Level_frame_counter));

Obj2C_RemoveCollision: /* loc_261BC: */
	w8(a0 + collision_property, 0);
}

void loc_261C2(void)
{
	w16(a0 + objoff_2E, 0);
}

/* loc_261C8: */
void Obj2C_CreateLeaves(void)
{
	SETW(d0, r16(a2 + x_vel)); /* mvabs.w x_vel(a2),d0 */
	if ((s16)W(d0) < 0)
		SETW(d0, -W(d0));
	if (W(d0) < 0x200) {
		SETW(d0, r16(a2 + y_vel)); /* mvabs.w y_vel(a2),d0 */
		if ((s16)W(d0) < 0)
			SETW(d0, -W(d0));
		if (W(d0) < 0x200) {
			loc_261C2();
			return;
		}
	}
	/* loc_261E4: */
	a3 = Obj2C_Speeds;
	d6 = 4 - 1;

	do {
		/* loc_261EC: */
		if (!AllocateObject())
			continue; /* loc_26278 */
		w8(a1 + id, ObjID_LeavesGenerator); /* load obj2C */
		w8(a1 + routine, 4);
		w16(a1 + x_pos, r16(a2 + x_pos));
		w16(a1 + y_pos, r16(a2 + y_pos));
		RandomNumber();
		SETW(d0, W(d0) & 0xF);
		SETW(d0, W(d0) - 8);
		w16(a1 + x_pos, r16(a1 + x_pos) + W(d0));
		SWAP(d0);
		SETW(d0, W(d0) & 0xF);
		SETW(d0, W(d0) - 8);
		w16(a1 + y_pos, r16(a1 + y_pos) + W(d0));
		w16(a1 + x_vel, r16(a3));
		a3 += 2;
		w16(a1 + y_vel, r16(a3));
		a3 += 2;
		if (r8(a2 + status) & (1 << status_player_x_flip))
			w16(a1 + x_vel, -r16(a1 + x_vel));
		w16(a1 + objoff_30, r16(a1 + x_pos));
		w16(a1 + objoff_34, r16(a1 + y_pos));
		SETB(d0, B(d0) & 1);
		w8(a1 + mapping_frame, B(d0));
		w32(a1 + mappings, Obj2C_MapUnc_2631E);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Leaves, 3, 1));
		w8(a1 + render_flags, 1 << render_flags_on_screen | 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 16 / 2);
		w8(a1 + priority, 1);
		w8(a1 + objoff_38, 4);
		/* d1 is set to a random number by the above call to RandomNumber */
		if (fix.leaves_angle) {
			w8(a1 + angle, B(d1));
		} else {
			/* This line makes no sense: the object being written to is the parent,
			 * not the child, and angle isn't used by the parent at all. The child,
			 * however, does use angle, so it would appear that this is a typo. */
			w8(a0 + angle, B(d1)); /* ??? */
		}
		/* loc_26278: */
	} while (dbf(&d6));
	SETW(d0, SndID_Leaves);
	PlaySound();
}

/* loc_26296: */
void Obj2C_Leaf(void)
{
	SETB(d0, r8(a0 + objoff_38));
	w8(a0 + angle, r8(a0 + angle) + B(d0));
	SETB(d0, B(d0) + r8(Vint_runcount + 3));
	SETW(d0, W(d0) & 0x1F);
	if (W(d0) == 0) {
		SETB(d0, B(d0) + B(d7));
		SETB(d0, B(d0) & 1);
		if (B(d0) != 0)
			w8(a0 + objoff_38, -r8(a0 + objoff_38));
	}
	d2 = r32(a0 + objoff_30);
	d3 = r32(a0 + objoff_34);
	SETW(d0, r16(a0 + x_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	SETW(d0, r16(a0 + y_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d3 += d0;
	w32(a0 + objoff_30, d2);
	w32(a0 + objoff_34, d3);
	SWAP(d2);
	SETW(d3, W(d3) & 3);
	SETW(d3, W(d3) + 4);
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d3));
	SETB(d0, r8(a0 + angle));
	CalcSine();
	SETW(d0, (s16)W(d0) >> 6);
	SETW(d0, W(d0) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d0));
	SETW(d1, (s16)W(d1) >> 6);
	SETW(d1, W(d1) + r16(a0 + objoff_34));
	w16(a0 + y_pos, W(d1));
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 0xB);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) ^ 2); /* bchg #1 */
	}
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject(); /* JmpTo29_DeleteObject */
		return;
	}
	DisplaySprite();
}
