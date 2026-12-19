/*
 * Object 48 - Round ball thing from OOZ that fires you off in a different
 * direction (sphere).
 * s2.asm: Obj48 (Sprite_25244) .. loc_254F2.
 */
#include "s2.h"

/* FIX: obj48_hurt_launch - a hurt character falling into the launcher goes through it while still getting the speed-doubling effect */

static void Obj48_Init(void);
static void Obj48_Main(void);
static void loc_252DC(void);
static void loc_252F0(void);
static void loc_253C6(void);
static void loc_25408(void);
static void loc_25474(void);
static void Obj48_MoveCharacter(void);
static void loc_254F2(void);

/* Sprite_25244: */
void Obj48(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj48_Index + EXT16(W(d0))));
	/* off_25262: */
	switch (W(d0)) {
	case 0: Obj48_Init(); break;
	case 2: Obj48_Main(); break;
	default: not_yet_fatal("Obj48: routine outside Obj48_Index");
	}
	SETB(d0, r8(a0 + objoff_2C));
	SETB(d0, B(d0) + r8(a0 + objoff_36));
	if (B(d0) == 0) {
		MarkObjGone(); /* JmpTo14_MarkObjGone */
		return;
	}
	DisplaySprite(); /* JmpTo15_DisplaySprite */
}

/* loc_25276: */
static void Obj48_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj48_MapUnc_254FE);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_LaunchBall, 3, 0));
	Adjust2PArtPointer();
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) & 0xF);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETW(d0, W(d0) + 4);
	SETW(d0, W(d0) + W(d0));
	/* byte_25266: Obj48_Properties: render_flags, objoff_3F */
	w8(a0 + render_flags, r8(Obj48_Properties + EXT16(W(d0))));
	w8(a0 + objoff_3F, r8(Obj48_Properties + 1 + EXT16(W(d0))));
	if (r8(a0 + objoff_3F) != 0)
		w8(a0 + objoff_3E, 1);
	w8(a0 + mapping_frame, r8(a0 + objoff_3F));
	w8(a0 + width_pixels, 80 / 2);
	w8(a0 + priority, 1);
	Obj48_Main();
}

/* loc_252C6: */
static void Obj48_Main(void)
{
	a1 = MainCharacter; /* a1=character */
	a4 = a0 + objoff_2C;
	d2 = objoff_2C;
	loc_252DC();
	a1 = Sidekick; /* a1=character */
	a4 = a0 + objoff_36;
	d2 = objoff_36;
	loc_252DC();
}

static void loc_252DC(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a4));
	index = W(d0);
	SETW(d0, r16(Obj48_Modes + EXT16(W(d0))));
	/* off_252E8: Obj48_Modes */
	switch (index) {
	case 0: loc_252F0(); break;
	case 2: loc_253C6(); break;
	case 4: loc_25474(); break;
	case 6: loc_254F2(); break;
	default: not_yet_fatal("Obj48: state outside Obj48_Modes");
	}
}

static void loc_252F0(void)
{
	if (r16(Debug_placement_mode) != 0)
		return; /* return_253C4 */
	SETW(d0, r16(a1 + x_pos));
	SETW(d0, W(d0) - r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x10);
	if (W(d0) >= 0x20)
		return;
	SETW(d1, r16(a1 + y_pos));
	SETW(d1, W(d1) - r16(a0 + y_pos));
	SETW(d1, W(d1) + 0x10);
	if (W(d1) >= 0x20)
		return;
	if (a1 == EXT16((u16)Sidekick)) {
		if (r16(Tails_CPU_routine) == 4) /* TailsCPU_Flying */
			return;
	}
	if (r8(a1 + routine) >= 6)
		return;
	if (r16(Debug_placement_mode) != 0)
		return;
	if (r8(a1 + status) & (1 << status_player_on_object)) {
		d0 = 0;
		SETB(d0, r8(a1 + interact));
		SETW(d0, W(d0) << object_size_bits);
		d0 += Object_RAM;
		a3 = d0; /* a3=object */
		w8(a3 + EXT16(W(d2)), 0);
	}
	SETW(d0, (u16)a0);
	SETW(d0, W(d0) - (u16)Object_RAM);
	SETW(d0, W(d0) >> object_size_bits);
	SETW(d0, W(d0) & 0x7F);
	w8(a1 + interact, B(d0));
	w8(a4, r8(a4) + 2);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + y_pos, r16(a0 + y_pos));
	if (fix.obj48_hurt_launch) {
		/* If Sonic/Tails fall into the launcher after being hurt, they will
		 * go through it while still activating the speed-doubling effect.
		 * Putting them into their normal state fixes the bug. */
		w8(a1 + routine, 2);
	}
	w8(a1 + obj_control, 0x81);
	w8(a1 + anim, 2);
	w16(a1 + inertia, 0x1000);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w8(a0 + status, r8(a0 + status) & ~(1 << status_npc_p1_pushing));
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_on_object);
	w8(a0 + mapping_frame, r8(a0 + objoff_3F));
	SETW(d0, SndID_Roll);
	PlaySound();
}

static void loc_253C6(void)
{
	if (r8(a0 + objoff_3E) != 0)
		goto loc_253EE;
	if (r8(a0 + mapping_frame) == 7) {
		loc_25408();
		return;
	}
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if ((s16)r16(a0 + anim_frame_duration) >= 0)
		return; /* return_253EC */
	w16(a0 + anim_frame_duration, 7);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	if (r8(a0 + mapping_frame) == 7)
		loc_25408();
	return;

loc_253EE:
	if (r8(a0 + mapping_frame) == 0) {
		loc_25408();
		return;
	}
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if ((s16)r16(a0 + anim_frame_duration) >= 0)
		return;
	w16(a0 + anim_frame_duration, 7);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) - 1);
	if (r8(a0 + mapping_frame) == 0)
		loc_25408();
}

static void loc_25408(void)
{
	w8(a4, r8(a4) + 2);
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) + 1);
	if (r8(a0 + status) & (1 << status_npc_x_flip))
		SETB(d0, B(d0) - 2);
	SETW(d0, W(d0) & 3);
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	/* word_25464: */
	w16(a1 + x_vel, r16(word_25464 + EXT16(W(d0))));
	w16(a1 + y_vel, r16(word_25464 + 2 + EXT16(W(d0))));
	w16(a0 + anim_frame_duration, 3);
	if ((s8)r8(a0 + subtype) >= 0)
		return; /* return_25462 */
	w8(a1 + obj_control, 0);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
	w8(a1 + jumping, 0);
	w8(a1 + routine, 2);
	w8(a4, 6);
	w16(a0 + objoff_3C, 7);
}

static void loc_25474(void)
{
	if (!(r8(a1 + render_flags) & (1 << render_flags_on_screen))) {
		w8(a1 + obj_control, 0);
		w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);
		w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object));
		w8(a4, 0);
		return;
	}

	/* loc_25492: */
	if (r8(a0 + objoff_2C) == 2)
		goto move;
	if (r8(a0 + objoff_36) == 2)
		goto move;
	w16(a0 + anim_frame_duration, r16(a0 + anim_frame_duration) - 1);
	if ((s16)r16(a0 + anim_frame_duration) >= 0)
		goto move;
	w16(a0 + anim_frame_duration, 1);
	if (r8(a0 + objoff_3E) != 0) {
		if (r8(a0 + mapping_frame) == 7)
			goto move;
		w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
		goto move;
	}
	/* loc_254C2: */
	if (r8(a0 + mapping_frame) == 0)
		goto move;
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) - 1);

move:
	Obj48_MoveCharacter();
}

/* update the position of Sonic/Tails between launchers
 * loc_254CC: */
static void Obj48_MoveCharacter(void)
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

static void loc_254F2(void)
{
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1);
	if ((s16)r16(a0 + objoff_3C) < 0)
		w8(a4, 0);
}
