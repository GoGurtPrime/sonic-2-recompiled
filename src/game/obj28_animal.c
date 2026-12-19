/*
 * Object 28 - Animal and the 100 points from a badnik.
 * s2.asm: Obj28 (Sprite_1188C) .. Obj28_FlyBounce, AnimalJump,
 * AnimalFaceSonic, ChkAnimalInRange.
 *
 * animal_ground_routine_base = objoff_30
 * animal_ground_x_vel = objoff_32
 * animal_ground_y_vel = objoff_34
 */
#include "s2.h"

/* bchg #render_flags.x_flip,render_flags(a0) */
static void bchg_x_flip(void)
{
	w8(a0 + render_flags, r8(a0 + render_flags) ^ (1 << render_flags_x_flip));
}

/* neg.w x_vel(a0) */
static void neg_x_vel(void)
{
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
}

/* Sprite_1188C: */
void Obj28(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj28_Index + EXT16(W(d0))));
	/* off_1189A: Obj28_Index */
	switch (index) {
	case 0x00: Obj28_Init(); break;
	case 0x02: Obj28_Main(); break;
	case 0x04: Obj28_Walk(); break;
	case 0x06: Obj28_Fly(); break;
	case 0x08: Obj28_Walk(); break;
	case 0x0A: Obj28_Walk(); break;
	case 0x0C: Obj28_Walk(); break;
	case 0x0E: Obj28_Fly(); break;
	case 0x10: Obj28_Walk(); break;
	case 0x12: Obj28_Fly(); break;
	case 0x14: Obj28_Walk(); break;
	case 0x16: Obj28_Walk(); break;
	case 0x18: Obj28_Walk(); break;
	case 0x1A: Obj28_Walk(); break;
	case 0x1C: Obj28_Prison(); break;
	/* These are the S1 ending actions: */
	case 0x1E: Obj28_FlickyWait(); break;
	case 0x20: Obj28_FlickyWait(); break;
	case 0x22: Obj28_FlickyJump(); break;
	case 0x24: Obj28_RabbitWait(); break;
	case 0x26: Obj28_LandJump(); break;
	case 0x28: Obj28_SingleBounce(); break;
	case 0x2A: Obj28_LandJump(); break;
	case 0x2C: Obj28_SingleBounce(); break;
	case 0x2E: Obj28_LandJump(); break;
	case 0x30: Obj28_FlyBounce(); break;
	case 0x32: Obj28_DoubleBounce(); break;
	default:   not_yet_fatal("Obj28: routine outside Obj28_Index");
	}
}

/* loc_119BE: */
void Obj28_Init(void)
{
	if (r8(a0 + subtype) == 0) {
		Obj28_InitRandom();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) + W(d0));
	w8(a0 + routine, B(d0));
	SETW(d0, W(d0) - 0x14);
	w16(a0 + art_tile, r16(Obj28_ArtLocations + EXT16(W(d0))));
	SETW(d0, W(d0) + W(d0));
	w32(a0 + mappings, r32(Obj28_Mappings + EXT16(W(d0))));
	a1 = Obj28_Speeds;
	w16(a0 + animal_ground_x_vel, r16(a1 + EXT16(W(d0))));
	w16(a0 + x_vel, r16(a1 + EXT16(W(d0))));
	w16(a0 + animal_ground_y_vel, r16(a1 + 2 + EXT16(W(d0))));
	w16(a0 + y_vel, r16(a1 + 2 + EXT16(W(d0))));
	Adjust2PArtPointer();
	w8(a0 + y_radius, 24 / 2);
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	w8(a0 + priority, 6);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + anim_frame_duration, 7);
	DisplaySprite();
}

/* loc_11A2C: */
void Obj28_InitRandom(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	RandomNumber();
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Animal_1, 0, 0));
	SETW(d0, W(d0) & 1);
	if (W(d0) != 0)
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Animal_2, 0, 0));
	d1 = 0;
	SETB(d1, r8(Current_Zone));
	SETW(d1, W(d1) + W(d1));
	SETW(d1, W(d1) + W(d0));
	a1 = Obj28_ZoneAnimals;
	SETB(d0, r8(a1 + EXT16(W(d1))));
	w8(a0 + animal_ground_routine_base, B(d0));
	SETW(d0, W(d0) << 3);
	a1 = Obj28_Properties;
	a1 += EXT16(W(d0));
	w16(a0 + animal_ground_x_vel, r16(a1));
	a1 += 2;
	w16(a0 + animal_ground_y_vel, r16(a1));
	a1 += 2;
	w32(a0 + mappings, r32(a1));
	a1 += 4;
	Adjust2PArtPointer();
	w8(a0 + y_radius, 24 / 2);
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	w8(a0 + priority, 6);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + anim_frame_duration, 7);
	w8(a0 + mapping_frame, 2);
	w16(a0 + y_vel, (u16)-0x400);
	if (r8(a0 + objoff_38) != 0) {
		w8(a0 + routine, 0x1C);
		w16(a0 + x_vel, 0);
		DisplaySprite();
		return;
	}
	if (AllocateObject()) {
		w8(a1 + id, ObjID_Points); /* load obj29 */
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		SETW(d0, r16(a0 + objoff_3E));
		SETW(d0, W(d0) >> 1);
		w8(a1 + mapping_frame, B(d0));
	}
	DisplaySprite();
}

/* loc_11ADE: */
void Obj28_Main(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	ObjectMoveAndFall();
	if ((s16)r16(a0 + y_vel) >= 0) {
		ObjCheckFloorDist();
		if ((s16)W(d1) < 0) {
			w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
			w16(a0 + x_vel, r16(a0 + animal_ground_x_vel));
			w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
			w8(a0 + mapping_frame, 1);
			SETB(d0, r8(a0 + animal_ground_routine_base));
			SETB(d0, B(d0) + B(d0));
			SETB(d0, B(d0) + 4);
			w8(a0 + routine, B(d0));
			if (r8(a0 + objoff_38) != 0 && (r8(Vint_runcount + 3) & (1 << 4))) {
				neg_x_vel();
				bchg_x_flip();
			}
		}
	}
	DisplaySprite();
}

/* loc_11B38: */
void Obj28_Walk(void)
{
	ObjectMoveAndFall();
	w8(a0 + mapping_frame, 1);
	if ((s16)r16(a0 + y_vel) >= 0) {
		w8(a0 + mapping_frame, 0);
		ObjCheckFloorDist();
		if ((s16)W(d1) < 0) {
			w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
			w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
		}
	}
	if (r8(a0 + subtype) != 0) {
		Obj28_ChkDel();
		return;
	}
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_11B74: */
void Obj28_Fly(void)
{
	ObjectMove();
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
	if ((s16)r16(a0 + y_vel) >= 0) {
		ObjCheckFloorDist();
		if ((s16)W(d1) < 0) {
			w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
			w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
			if (r8(a0 + subtype) != 0 && r8(a0 + subtype) != 0xA) {
				neg_x_vel();
				bchg_x_flip();
			}
		}
	}
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) < 0) {
		w8(a0 + anim_frame_duration, 1);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 1);
	}
	if (r8(a0 + subtype) != 0) {
		Obj28_ChkDel();
		return;
	}
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_11BD8: */
void Obj28_ChkDel(void)
{
	bool borrow;

	SETW(d0, r16(a0 + x_pos));
	borrow = W(d0) < r16(MainCharacter + x_pos);
	SETW(d0, W(d0) - r16(MainCharacter + x_pos));
	if (!borrow) {
		SETW(d0, W(d0) - 0x180);
		if ((s16)W(d0) < 0) {
			if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
				DeleteObject();
				return;
			}
		}
	}
	DisplaySprite();
}

/* loc_11BF4: */
void Obj28_Prison(void)
{
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) {
		DeleteObject();
		return;
	}
	w16(a0 + objoff_36, r16(a0 + objoff_36) - 1);
	if (r16(a0 + objoff_36) == 0) {
		w8(a0 + routine, 2);
		w8(a0 + priority, 1);
	}
	DisplaySprite();
}

/* loc_11C14: */
void Obj28_FlickyWait(void)
{
	if (ChkAnimalInRange()) { /* bcc.s + */
		w16(a0 + x_vel, r16(a0 + animal_ground_x_vel));
		w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
		w8(a0 + routine, 0xE);
		Obj28_Fly();
		return;
	}
	Obj28_ChkDel();
}

/* loc_11C34: */
void Obj28_FlickyJump(void)
{
	ChkAnimalInRange();
	if ((s16)W(d0) < 0) { /* bpl.s + */
		w16(a0 + x_vel, 0);
		w16(a0 + animal_ground_x_vel, 0);
		ObjectMove();
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
		AnimalJump();
		AnimalFaceSonic();
		w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
		if ((s8)r8(a0 + anim_frame_duration) < 0) {
			w8(a0 + anim_frame_duration, 1);
			w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
			w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 1);
		}
	}
	Obj28_ChkDel();
}

/* loc_11C6E: */
void Obj28_RabbitWait(void)
{
	ChkAnimalInRange();
	if ((s16)W(d0) >= 0) { /* bpl.s ++ (Obj28_DoubleBounce's bra.w Obj28_ChkDel) */
		Obj28_ChkDel();
		return;
	}
	w16(a0 + x_vel, r16(a0 + animal_ground_x_vel));
	w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
	w8(a0 + routine, 4);
	Obj28_Walk();
}

/* loc_11C8A: */
void Obj28_DoubleBounce(void)
{
	ObjectMoveAndFall();
	w8(a0 + mapping_frame, 1);
	if ((s16)r16(a0 + y_vel) >= 0) {
		w8(a0 + mapping_frame, 0);
		ObjCheckFloorDist();
		if ((s16)W(d1) < 0) {
			w8(a0 + objoff_29, (u8)~r8(a0 + objoff_29));
			if (r8(a0 + objoff_29) == 0) {
				neg_x_vel();
				bchg_x_flip();
			}
			w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
			w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
		}
	}
	Obj28_ChkDel();
}

/* loc_11CC8: */
void Obj28_LandJump(void)
{
	ChkAnimalInRange();
	if ((s16)W(d0) < 0) {
		w16(a0 + x_vel, 0);
		w16(a0 + animal_ground_x_vel, 0);
		ObjectMoveAndFall();
		AnimalJump();
		AnimalFaceSonic();
	}
	Obj28_ChkDel();
}

/* loc_11CE6: */
void Obj28_SingleBounce(void)
{
	ChkAnimalInRange();
	if ((s16)W(d0) < 0) {
		ObjectMoveAndFall();
		w8(a0 + mapping_frame, 1);
		if ((s16)r16(a0 + y_vel) >= 0) {
			w8(a0 + mapping_frame, 0);
			ObjCheckFloorDist();
			if ((s16)W(d1) < 0) {
				neg_x_vel();
				bchg_x_flip();
				w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
				w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
			}
		}
	}
	Obj28_ChkDel();
}

/* loc_11D24: */
void Obj28_FlyBounce(void)
{
	ChkAnimalInRange();
	if ((s16)W(d0) < 0) {
		ObjectMove();
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
		if ((s16)r16(a0 + y_vel) >= 0) {
			ObjCheckFloorDist();
			if ((s16)W(d1) < 0) {
				w8(a0 + objoff_29, (u8)~r8(a0 + objoff_29));
				if (r8(a0 + objoff_29) == 0) {
					neg_x_vel();
					bchg_x_flip();
				}
				w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
				w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
			}
		}
		w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
		if ((s8)r8(a0 + anim_frame_duration) < 0) {
			w8(a0 + anim_frame_duration, 1);
			w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
			w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 1);
		}
	}
	Obj28_ChkDel();
}

/* sub_11D78: */
void AnimalJump(void)
{
	w8(a0 + mapping_frame, 1);
	if ((s16)r16(a0 + y_vel) < 0)
		return;
	w8(a0 + mapping_frame, 0);
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0)
		return;
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + y_vel, r16(a0 + animal_ground_y_vel));
}

/* sub_11DA0: */
void AnimalFaceSonic(void)
{
	bool borrow;

	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_x_flip);
	SETW(d0, r16(a0 + x_pos));
	borrow = W(d0) < r16(MainCharacter + x_pos);
	SETW(d0, W(d0) - r16(MainCharacter + x_pos));
	if (!borrow)
		return;
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip));
}

/* sub_11DB8: returns the carry (borrow) of the final subtraction; callers
 * that test the sign look at d0. */
bool ChkAnimalInRange(void)
{
	bool borrow;

	SETW(d0, r16(MainCharacter + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	borrow = W(d0) < 0xB8;
	SETW(d0, W(d0) - 0xB8);
	return borrow;
}
