/*
 * Object 66 - Yellow spring walls from MTZ.
 * s2.asm: Obj66 (Sprite_26F58) .. loc_2704C.
 */
#include "s2.h"

/* FIX: spring_wall_rolljump - MTZ's spring walls do not clear the roll-jump flag, so the player can get stuck */

/* Sprite_26F58: */
void Obj66(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj66_Index + EXT16(W(d0))));
	/* off_26F66: Obj66_Index */
	switch (W(d0)) {
	case 0: Obj66_Init(); break;
	case 2: Obj66_Main(); break;
	default: not_yet_fatal("Obj66: routine outside Obj66_Index");
	}
}

/* loc_26F6A: */
void Obj66_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj66_MapUnc_27120);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Powerups, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 16 / 2);
	w8(a0 + priority, 4);
	w8(a0 + y_radius, 128 / 2);
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) >> 4);
	SETB(d0, B(d0) & 7);
	w8(a0 + mapping_frame, B(d0));
	if (B(d0) != 0)
		w8(a0 + y_radius, 256 / 2);
	Obj66_Main();
}

/* The check made after each character's SolidObject_Always_SingleCharacter. */
static void Obj66_CheckBounce(void)
{
	bool carry;

	if (B(d4) != 1)
		return;
	if (!(r8(a1 + status) & (1 << status_player_in_air)))
		return;
	SETB(d1, r8(a0 + status));
	SETW(d0, r16(a0 + x_pos));
	carry = W(d0) < r16(a1 + x_pos);
	SETW(d0, W(d0) - r16(a1 + x_pos));
	if (!carry)
		SETB(d1, B(d1) ^ (1 << status_player_x_flip));
	SETB(d1, B(d1) & (1 << status_player_x_flip));
	if (B(d1) != 0)
		return;
	loc_27042();
}

/* loc_26FAE: */
void Obj66_Main(void)
{
	SETW(d1, 0x13);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	{
		SAVE_REGS(); /* movem.l d1-d4,-(sp) */
		SolidObject_Always_SingleCharacter();
		Obj66_CheckBounce();
		/* loc_26FF6: */
		RESTORE_D(1); RESTORE_D(2); RESTORE_D(3); RESTORE_D(4);
	}
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Always_SingleCharacter();
	Obj66_CheckBounce();
	/* loc_2702C: */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) > 0x280) {
		DeleteObject(); /* JmpTo33_DeleteObject */
		return;
	}
	/* (REV00 displayed this object in Debug Mode here) */
}

void loc_27042(void)
{
	/* REV00 didn't prevent the player from bouncing if they were hurt or dead */
	if (r8(a1 + routine) >= 4)
		return;
	loc_2704C();
}

void loc_2704C(void)
{
	w16(a1 + x_vel, r16(a0 + objoff_30));
	w16(a1 + x_vel, -0x800);
	w16(a1 + y_vel, -0x800);
	w8(a1 + status, r8(a1 + status) | 1 << status_player_x_flip);
	if (!(r8(a0 + status) & (1 << status_npc_x_flip))) {
		w8(a1 + status, r8(a1 + status) & ~(1 << status_player_x_flip));
		w16(a1 + x_vel, -r16(a1 + x_vel));
	}
	w16(a1 + move_lock, 0xF);
	w16(a1 + inertia, r16(a1 + x_vel));
	if (!(r8(a1 + status) & (1 << status_player_rolling)))
		w8(a1 + anim, AniIDSonAni_Walk);
	SETB(d0, r8(a0 + subtype));
	if ((s8)B(d0) < 0)
		w16(a1 + y_vel, 0);
	if (d0 & 1) {
		w16(a1 + inertia, 1);
		w8(a1 + flip_angle, 1);
		w8(a1 + anim, AniIDSonAni_Walk);
		w8(a1 + flips_remaining, 1);
		w8(a1 + flip_speed, 8);
		if (!(d0 & 2))
			w8(a1 + flips_remaining, 3);
		if (r8(a1 + status) & (1 << status_player_x_flip)) {
			w8(a1 + flip_angle, -r8(a1 + flip_angle));
			w16(a1 + inertia, -r16(a1 + inertia));
		}
	}
	/* loc_270DC: */
	SETB(d0, B(d0) & 0xC);
	if (B(d0) == 4) {
		w8(a1 + top_solid_bit, 0xC);
		w8(a1 + lrb_solid_bit, 0xD);
	}
	if (B(d0) == 8) {
		w8(a1 + top_solid_bit, 0xE);
		w8(a1 + lrb_solid_bit, 0xF);
	}
	w8(a0 + status, r8(a0 + status) & ~(1 << p1_pushing_bit));
	w8(a0 + status, r8(a0 + status) & ~(1 << p2_pushing_bit));
	if (fix.spring_wall_rolljump) {
		/* Clear the player's 'roll-jumping' flag, to unlock their controls
		 * and prevent them from getting stuck. */
		w8(a1 + status, r8(a1 + status) & ~(1 << status_player_rolljumping));
	}
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_pushing));
	SETW(d0, SndID_Spring);
	PlaySound();
}
