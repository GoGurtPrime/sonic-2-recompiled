/*
 * Object 46 - Ball from OOZ (unused, beta leftover).
 * s2.asm: Obj46 (Sprite_24A16) .. loc_24C32.
 */
#include "s2.h"

static void Obj46_Init(void);
static void Obj46_Inactive(void);
static void Obj46_Moving(void);
static void Obj46_PressureSpring(void);
static void loc_24BF0(void);

/* Sprite_24A16: */
void Obj46(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj46_Index + EXT16(W(d0))));
	/* off_24A24: */
	switch (W(d0)) {
	case 0: Obj46_Init(); break;           /* Init */
	case 2: Obj46_Inactive(); break;       /* Ball inactive */
	case 4: Obj46_Moving(); break;         /* Ball moving */
	case 6: Obj46_PressureSpring(); break; /* Pressure Spring */
	default: not_yet_fatal("Obj46: routine outside Obj46_Index");
	}
}

/* loc_24A2C: */
static void Obj46_Init(void)
{
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 addr = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		bool was_set;
		w8(addr, r8(addr) & ~(1 << 7));
		was_set = r8(addr) & 1;
		w8(addr, r8(addr) | 1);
		if (was_set) {
			DeleteObject(); /* JmpTo25_DeleteObject */
			return;
		}
	}
	/* loads the ball itself */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + y_radius, 30 / 2);
	w8(a0 + x_radius, 30 / 2);
	w32(a0 + mappings, Obj46_MapUnc_24C52);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_BallThing, 3, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w16(a0 + objoff_34, r16(a0 + x_pos));
	w16(a0 + objoff_36, r16(a0 + y_pos));
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + mapping_frame, 0);
	w16(a0 + objoff_14, 0);
	w8(a0 + objoff_1F, 1);

	/* Obj46_InitPressureSpring: loads the spring under the ball */
	if (AllocateObject()) {
		w8(a1 + id, ObjID_OOZBall); /* load obj46 */
		w8(a1 + routine, r8(a1 + routine) + 6);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
		w16(a1 + y_pos, r16(a1 + y_pos) + 0x12);
		w32(a1 + mappings, Obj45_MapUnc_2451A);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_PushSpring, 2, 0));
		w8(a1 + render_flags, r8(a1 + render_flags) | 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + priority, 4);
		w8(a1 + mapping_frame, 9);
		w32(a1 + objoff_3C, a0);
	}
	w32(a0 + objoff_3C, a1);
	Obj46_Inactive();
}

/* loc_24AEA: */
static void Obj46_Inactive(void)
{
	if (!(r8(Ctrl_2_Press) & (1 << button_A))) {
		a2 = ButtonVine_Trigger;
		d0 = 0;
		SETB(d0, r8(a0 + subtype));
		SETW(d0, W(d0) >> 4);
		if (r8(a2 + EXT16(W(d0))) == 0)
			goto skip;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + status, r8(a0 + status) | 1 << status_npc_y_flip);
	w16(a0 + y_vel, (u16)-0x300);
	w16(a0 + objoff_14, 0x100);
	a1 = r32(a0 + objoff_3C); /* a1=object */
	w8(a1 + objoff_30, 1);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		w16(a0 + objoff_14, (u16)-r16(a0 + objoff_14));
skip:
	loc_24BF0();
	MarkObjGone();
}

/* loc_24B38: */
static void Obj46_Moving(void)
{
	u16 saved_x = r16(a0 + x_pos); /* move.w x_pos(a0),-(sp) */

	ObjectMove();
	if (r8(a0 + status) & (1 << status_npc_y_flip)) {
		w16(a0 + y_vel, r16(a0 + y_vel) + 0x18);
		if ((s16)r16(a0 + y_vel) >= 0) {
			SETW(d0, r16(Camera_Max_Y_pos));
			SETW(d0, W(d0) + screen_height);
			if (W(d0) < r16(a0 + y_pos))
				goto loc_24BC4;
			ObjCheckFloorDist();
			if ((s16)W(d1) < 0) {
				w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
				w16(a0 + y_vel, 0);
				w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_y_flip));
				w16(a0 + x_vel, 0x100);
				if (r8(a0 + status) & (1 << status_npc_x_flip))
					w16(a0 + x_vel, (u16)-r16(a0 + x_vel));
			}
		}
	} else {
		/* loc_24B8C: */
		ObjCheckFloorDist();
		if ((s16)W(d1) >= 8)
			w8(a0 + status, r8(a0 + status) | 1 << status_npc_y_flip);
		else
			w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* loc_24BA0 */
	}

	/* loc_24BA4: */
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	SETW(d2, 0x10);
	SETW(d3, 0x11);
	SETW(d4, saved_x);
	SolidObject();
	loc_24BF0();
	MarkObjGone();
	return;

loc_24BC4:
	SETW(d4, saved_x);
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 addr = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(addr, r8(addr) & ~(1 << 7));
	}
	/* BranchTo_JmpTo25_DeleteObject: */
	DeleteObject();
}

/* loc_24BDC: */
static void Obj46_PressureSpring(void)
{
	if (r8(a0 + objoff_30) != 0) {
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) - 1);
		if (r8(a0 + mapping_frame) == 0)
			w8(a0 + objoff_30, 0);
	}
	MarkObjGone();
}

static void loc_24BF0(void)
{
	bool carry;

	if (r8(a0 + mapping_frame) != 0) {
		w8(a0 + mapping_frame, 0);
		return;
	}
	SETB(d0, r8(a0 + objoff_14));
	if (B(d0) == 0)
		goto loc_24C2A;
	if ((s8)B(d0) < 0)
		goto loc_24C32;
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		goto loc_24C2A;
	SETB(d0, -B(d0));
	carry = B(d0) + 8 > 0xFF;
	SETB(d0, B(d0) + 8);
	if (!carry)
		d0 = 0;
	w8(a0 + anim_frame_duration, B(d0));
	SETB(d0, r8(a0 + objoff_1F));
	SETB(d0, B(d0) + 1);
	if (B(d0) == 4)
		d0 = 1;
	w8(a0 + objoff_1F, B(d0));

loc_24C2A:
	w8(a0 + mapping_frame, r8(a0 + objoff_1F));
	return;

loc_24C32:
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		goto loc_24C2A;
	carry = B(d0) + 8 > 0xFF;
	SETB(d0, B(d0) + 8);
	if (!carry)
		d0 = 0;
	w8(a0 + anim_frame_duration, B(d0));
	SETB(d0, r8(a0 + objoff_1F));
	SETB(d0, B(d0) - 1);
	if (B(d0) == 0)
		d0 = 3;
	w8(a0 + objoff_1F, B(d0));
	goto loc_24C2A;
}
