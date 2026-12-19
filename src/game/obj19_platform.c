/*
 * Object 19 - Platform from CPZ, OOZ and WFZ.
 * s2.asm: Obj19 (Sprite_22018) .. Obj19_MoveRoutine8.
 *
 * objoff_30 = initial x position
 * objoff_32 = initial y position
 */
#include "s2.h"

void Obj19_Init(void);
void Obj19_Main(void);
void Obj19_Move(void);
void Obj19_MoveRoutine1(void);
void Obj19_MoveRoutine2(void);
void Obj19_MoveRoutine2_Part2(void);
void Obj19_MoveRoutine3(void);
void Obj19_MoveRoutine4(void);
void Obj19_MoveRoutine5(void);
void Obj19_MoveRoutineNull(void);
void Obj19_MoveRoutine6(void);
void Obj19_MoveRoutine7(void);
void Obj19_MoveRoutine8(void);

/* Sprite_22018: */
void Obj19(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj19_Index + EXT16(W(d0))));
	/* off_22026: Obj19_States: Obj19_Index */
	switch (index) {
	case 0x0: Obj19_Init(); break;
	case 0x2: Obj19_Main(); break;
	default:  not_yet_fatal("Obj19: routine outside Obj19_Index");
	}
}

/* loc_22032: */
void Obj19_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj19_Main */
	w32(a0 + mappings, Obj19_MapUnc_2222A);

	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CPZElevator, 3, 0)); /* set default art */

	if (r8(Current_Zone) == oil_ocean_zone) /* are we in OOZ? */
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_OOZElevator, 3, 0)); /* set OOZ art */
	if (r8(Current_Zone) == wing_fortress_zone) /* are we in WFZ? */
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_WfzFloatingPlatform, 1, 1)); /* set WTZ art */
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) >> 3);
	SETW(d0, W(d0) & 0x1E);
	a2 = Obj19_SubtypeProperties + EXT16(W(d0));
	w8(a0 + width_pixels, r8(a2));
	a2 += 1;
	w8(a0 + mapping_frame, r8(a2));
	a2 += 1;
	w8(a0 + priority, 4);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + objoff_32, r16(a0 + y_pos));
	w8(a0 + subtype, r8(a0 + subtype) & 0xF);
	if (r8(a0 + subtype) == 3) {
		if (r8(a0 + status) & (1 << status_npc_x_flip))
			goto loc_220B2;
	}
/* loc_220AA: */
	if (r8(a0 + subtype) != 7) {
		Obj19_Main();
		return;
	}
loc_220B2:
	w16(a0 + y_pos, r16(a0 + y_pos) - 0xC0);
	Obj19_Main();
}

/* loc_220B8: */
void Obj19_Main(void)
{
	u16 saved_x = r16(a0 + x_pos);

	Obj19_Move();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d3, 0x11);
	SETW(d4, saved_x);
	PlatformObject();
	SETW(d0, r16(a0 + objoff_30));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_220E8: */
void Obj19_Move(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	SETW(d0, W(d0) + W(d0));
	index = W(d0);
	SETW(d1, r16(Obj19_MoveTypes + EXT16(W(d0))));
	/* off_220FC: Obj19_MoveTypes */
	switch (index) {
	case 0x00: Obj19_MoveRoutine1(); break;
	case 0x02: Obj19_MoveRoutine2(); break;
	case 0x04: Obj19_MoveRoutine3(); break;
	case 0x06: Obj19_MoveRoutine4(); break;
	case 0x08: Obj19_MoveRoutine5(); break;
	case 0x0A: Obj19_MoveRoutineNull(); break;
	case 0x0C:
	case 0x0E: Obj19_MoveRoutine6(); break;
	case 0x10:
	case 0x12:
	case 0x14:
	case 0x16: Obj19_MoveRoutine7(); break;
	case 0x18:
	case 0x1A:
	case 0x1C:
	case 0x1E: Obj19_MoveRoutine8(); break;
	default:   not_yet_fatal("Obj19_Move: subtype outside Obj19_MoveTypes");
	}
}

/* loc_2211C: */
void Obj19_MoveRoutine1(void)
{
	SETB(d0, r8(Oscillating_Data + 8));
	SETW(d1, 0x40);
	Obj19_MoveRoutine2_Part2();
}

/* loc_22126: */
void Obj19_MoveRoutine2(void)
{
	SETB(d0, r8(Oscillating_Data + 0xC));
	SETW(d1, 0x60);
	Obj19_MoveRoutine2_Part2();
}

/* loc_2212E: */
void Obj19_MoveRoutine2_Part2(void)
{
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + W(d1));
	}
	SETW(d1, r16(a0 + objoff_30));
	SETW(d1, W(d1) - W(d0));
	w16(a0 + x_pos, W(d1));
}

/* loc_22146: */
void Obj19_MoveRoutine3(void)
{
	SETB(d0, r8(Oscillating_Data + 0x1C));
	SETW(d1, 0x80);
	if (r8(a0 + status) & (1 << status_npc_x_flip)) {
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + W(d1));
	}
	SETW(d1, r16(a0 + objoff_32));
	SETW(d1, W(d1) - W(d0));
	w16(a0 + y_pos, W(d1));
}

/* loc_22166: */
void Obj19_MoveRoutine4(void)
{
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & standing_mask);
	if (B(d0) == 0)
		return;
	w8(a0 + subtype, r8(a0 + subtype) + 1);
}

/* loc_22176: */
void Obj19_MoveRoutine5(void)
{
	ObjectMove();
	d1 = 8;
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) - 0x60);
	if (!(W(d0) >= r16(a0 + y_pos)))
		SETW(d1, -W(d1));
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
	if (r16(a0 + y_vel) != 0) {
		Obj19_MoveRoutineNull();
		return;
	}
	w8(a0 + subtype, r8(a0 + subtype) + 1);
	Obj19_MoveRoutineNull();
}

/* return_22196: */
void Obj19_MoveRoutineNull(void)
{
}

/* loc_22198: */
void Obj19_MoveRoutine6(void)
{
	ObjectMove();
	d1 = 8;
	SETW(d0, r16(a0 + objoff_32));
	SETW(d0, W(d0) - 0x60);
	if (!(W(d0) >= r16(a0 + y_pos)))
		SETW(d1, -W(d1));
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d1));
}

/* loc_221B4: */
void Obj19_MoveRoutine7(void)
{
	u32 tmp;

	SETB(d1, r8(Oscillating_Data + 0x38));
	SETB(d1, B(d1) - 0x40);
	SETW(d1, EXT8(B(d1)));
	SETB(d2, r8(Oscillating_Data + 0x3C));
	SETB(d2, B(d2) - 0x40);
	SETW(d2, EXT8(B(d2)));
	if (d0 & (1 << 2)) {
		SETW(d1, -W(d1));
		SETW(d2, -W(d2));
	}
	if (d0 & (1 << 1)) {
		SETW(d1, -W(d1));
		tmp = d1; d1 = d2; d2 = tmp;
	}
	SETW(d1, W(d1) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d1));
	SETW(d2, W(d2) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d2));
}

/* loc_221EE: */
void Obj19_MoveRoutine8(void)
{
	u32 tmp;

	SETB(d1, r8(Oscillating_Data + 0x38));
	SETB(d1, B(d1) - 0x40);
	SETW(d1, EXT8(B(d1)));
	SETB(d2, r8(Oscillating_Data + 0x3C));
	SETB(d2, B(d2) - 0x40);
	SETW(d2, EXT8(B(d2)));
	if (d0 & (1 << 2)) {
		SETW(d1, -W(d1));
		SETW(d2, -W(d2));
	}
	if (d0 & (1 << 1)) {
		SETW(d1, -W(d1));
		tmp = d1; d1 = d2; d2 = tmp;
	}
	SETW(d1, -W(d1));
	SETW(d1, W(d1) + r16(a0 + objoff_30));
	w16(a0 + x_pos, W(d1));
	SETW(d2, W(d2) + r16(a0 + objoff_32));
	w16(a0 + y_pos, W(d2));
}
