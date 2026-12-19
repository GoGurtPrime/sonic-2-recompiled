/*
 * Object 36 - Spikes. s2.asm: Obj36 (Sprite_15900), Obj36_Init,
 * Obj36_Upright, Obj36_Sideways, Obj36_Upsidedown, Touch_ChkHurt2,
 * MoveSpikes (sub_15AC6), MoveSpikes_Still, MoveSpikes_Vertical,
 * MoveSpikes_Horizontal, MoveSpikes_Delay (sub_15B06), MoveSpikes_ChkDir,
 * MoveSpikes_Retract.
 *
 * OST Variables:
 *   spikes_base_x_pos     = objoff_30 ; original x-position
 *   spikes_base_y_pos     = objoff_32 ; original y-position
 *   spikes_retract_offset = objoff_34 ; actual position relative to base position
 *   spikes_retract_state  = objoff_36 ; 0 = positive offset, 1 = original position
 *   spikes_retract_timer  = objoff_38 ; delay, before spikes move again
 */
#include "s2.h"

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* ----------------------------------------------------------------------------
 * Object 36 - Spikes
 * ----------------------------------------------------------------------------
 * Sprite_15900: */
void Obj36(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	/* off_1590E: */
	SETW(d1, r16(Obj36_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: Obj36_Init(); break;       /* 0 */
	case 0x2: Obj36_Upright(); break;    /* 2 */
	case 0x4: Obj36_Sideways(); break;   /* 4 */
	case 0x6: Obj36_Upsidedown(); break; /* 6 */
	default:  not_yet_fatal("Obj36: routine outside Obj36_Index");
	}
}

/* loc_15926: */
void Obj36_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj36_Upright */
	w32(a0 + mappings, Obj36_MapUnc_15B68);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Spikes, 1, 0));
	w8(a0 + render_flags, r8(a0 + render_flags) | (1 << render_flags_level_fg));
	w8(a0 + priority, 4);
	SETB(d0, r8(a0 + subtype));
	w8(a0 + subtype, r8(a0 + subtype) & 0xF); /* lower 4 bits determine behavior, upper bits need to be removed */
	SETW(d0, W(d0) & 0xF0);
	a1 = Obj36_InitData;                      /* upper 4 bits determine size and orientation */
	SETW(d0, W(d0) >> 3);                     /* use upper 4 bits * 2 as offset */
	a1 += EXT16(W(d0));
	w8(a0 + width_pixels, r8(a1)); a1 += 1;
	w8(a0 + y_radius, r8(a1)); a1 += 1;
	SETW(d0, W(d0) >> 1);                     /* use upper 4 bits to determine mappings frame */
	w8(a0 + mapping_frame, B(d0));
	if (B(d0) >= 4) {                         /* do spikes face sideways? */
		w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj36_Sideways */
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_HorizSpike, 1, 0));
	}
	if (r8(a0 + status) & (1 << status_npc_y_flip)) /* are spikes upside-down? */
		w8(a0 + routine, 6);                         /* => Obj36_Upsidedown */
	w16(a0 + spikes_base_x_pos, r16(a0 + x_pos));
	w16(a0 + spikes_base_y_pos, r16(a0 + y_pos));
	Adjust2PArtPointer();
}

/* loc_15996: */
void Obj36_Upright(void)
{
	MoveSpikes();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SETB(d6, r8(a0 + status));
	SETB(d6, B(d6) & standing_mask); /* are Sonic or Tails standing on the object? */
	if (B(d6) != 0) {
		SETB(d0, B(d6));
		SETB(d0, B(d0) & p1_standing); /* is Sonic standing on the object? */
		if (B(d0) != 0) {
			a1 = MainCharacter; /* a1=character */
			Touch_ChkHurt2();
		}
		SETB(d6, B(d6) & p2_standing); /* is Tails standing on the object? */
		if (B(d6) != 0) {
			a1 = Sidekick; /* a1=character */
			Touch_ChkHurt2();
		}
	}

	/* loc_159DE: Obj36_UprightEnd: */
	SETW(d0, r16(a0 + spikes_base_x_pos));
	MarkObjGone2();
}

/* loc_159E6: */
void Obj36_Sideways(void)
{
	u16 saved_x_pos = r16(a0 + x_pos);
	MoveSpikes();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, saved_x_pos);
	SolidObject();
	SWAP(d6);
	SETW(d6, W(d6) & touch_side_mask); /* are Sonic or Tails pushing against the side? */
	if (W(d6) != 0) {
		SETB(d0, B(d6));
		SETB(d0, B(d0) & p1_touch_side); /* is Sonic pushing against the side? */
		if (B(d0) != 0) {
			a1 = MainCharacter; /* a1=character */
			Touch_ChkHurt2();
			w8(a0 + status, r8(a0 + status) & ~(1 << p1_pushing_bit));
		}
		SETB(d6, B(d6) & p2_touch_side); /* is Tails pushing against the side? */
		if (B(d6) != 0) {
			a1 = Sidekick; /* a1=character */
			Touch_ChkHurt2();
			w8(a0 + status, r8(a0 + status) & ~(1 << p2_pushing_bit));
		}
	}

	/* loc_15A3A: Obj36_SidewaysEnd: */
	SETW(d0, r16(a0 + spikes_base_x_pos));
	MarkObjGone2();
}

/* loc_15A42: */
void Obj36_Upsidedown(void)
{
	MoveSpikes();
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels));
	SETW(d1, W(d1) + 0xB);
	d2 = 0;
	SETB(d2, r8(a0 + y_radius));
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	SolidObject();
	SWAP(d6);
	SETW(d6, W(d6) & touch_bottom_mask); /* are Sonic or Tails touching the bottom? */
	if (W(d6) != 0) {
		SETB(d0, B(d6));
		SETB(d0, B(d0) & p1_touch_bottom); /* is Sonic touching the bottom? */
		if (B(d0) != 0) {
			a1 = MainCharacter; /* a1=character */
			Touch_ChkHurt2();
		}
		SETB(d6, B(d6) & p2_touch_bottom); /* is Tails touching the bottom? */
		if (B(d6) != 0) {
			a1 = Sidekick; /* a1=character */
			Touch_ChkHurt2();
		}
	}

	/* loc_15A88: Obj36_UpsidedownEnd: */
	SETW(d0, r16(a0 + spikes_base_x_pos));
	MarkObjGone2();
}

/* ---------------------------------------------------------------------------
 * Subroutine for checking if Sonic/Tails should be hurt and hurting them if so
 * unlike Touch_ChkHurt, the character is at a1 instead of a0
 * --------------------------------------------------------------------------- */
void Touch_ChkHurt2(void)
{
	if (r8(a1 + status_secondary) & (1 << status_secondary_invincible)) /* is character invincible? */
		return;                                                          /* if yes, branch */
	if (r16(a1 + invulnerable_time) != 0) /* is character invulnerable? */
		return;                            /* if yes, branch */
	if (r8(a1 + routine) >= 4) /* is the character hurt, dying, etc. ? */
		return;                 /* if yes, branch */
	d3 = r32(a1 + y_pos);
	SETW(d0, r16(a1 + y_vel));
	d0 = (u32)EXT16(W(d0));
	d0 <<= 8;
	d3 -= d0;
	w32(a1 + y_pos, d3);
	a2 = a0;
	a0 = a1;
	HurtCharacter();
	a0 = a2;
}

/* ---------------------------------------------------------------------------
 * handles direction, timing and movement of moving spikes
 * sub_15AC6: */
void MoveSpikes(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	SETW(d0, W(d0) + W(d0));
	/* off_15AD6: */
	SETW(d1, r16(MoveSpikes_Behaviors + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: MoveSpikes_Still(); break;      /* 0 */
	case 0x2: MoveSpikes_Vertical(); break;   /* 1 */
	case 0x4: MoveSpikes_Horizontal(); break; /* 2 */
	default:  not_yet_fatal("MoveSpikes: subtype outside MoveSpikes_Behaviors");
	}
}

/* return_15ADC: */
void MoveSpikes_Still(void)
{
}

/* loc_15ADE: */
void MoveSpikes_Vertical(void)
{
	MoveSpikes_Delay();
	d0 = 0;
	SETB(d0, r8(a0 + spikes_retract_offset));
	SETW(d0, W(d0) + r16(a0 + spikes_base_y_pos)); /* apply offset to y-position */
	w16(a0 + y_pos, W(d0));
}

/* loc_15AF2: */
void MoveSpikes_Horizontal(void)
{
	MoveSpikes_Delay();
	d0 = 0;
	SETB(d0, r8(a0 + spikes_retract_offset));
	SETW(d0, W(d0) + r16(a0 + spikes_base_x_pos)); /* apply offset to x-position */
	w16(a0 + x_pos, W(d0));
}

/* sub_15B06: */
void MoveSpikes_Delay(void)
{
	if (r16(a0 + spikes_retract_timer) == 0) { /* is it time for spikes to move again? */
		MoveSpikes_ChkDir();                    /* if yes, branch */
		return;
	}
	w16(a0 + spikes_retract_timer, r16(a0 + spikes_retract_timer) - 1); /* else, decrement timer */
	if (r16(a0 + spikes_retract_timer) != 0)
		return; /* branch, if timer didn't reach 0 */
	if (!(r8(a0 + render_flags) & (1 << render_flags_on_screen))) /* are spikes on screen? */
		return;                                                    /* if not, branch */
	SETW(d0, SndID_SpikesMove); /* play spike movement sount */
	PlaySound();
}

/* loc_15B24: */
void MoveSpikes_ChkDir(void)
{
	if (r16(a0 + spikes_retract_state) == 0) { /* do spikes need to move away from initial position? */
		MoveSpikes_Retract();                   /* if yes, branch */
		return;
	}
	bool borrow = r16(a0 + spikes_retract_offset) < 0x800;
	w16(a0 + spikes_retract_offset, r16(a0 + spikes_retract_offset) - 0x800); /* subtract 8 pixels from offset */
	if (!borrow)
		return; /* branch, if offset is not yet 0 */
	w16(a0 + spikes_retract_offset, 0);
	w16(a0 + spikes_retract_state, 0); /* switch state */
	w16(a0 + spikes_retract_timer, 60); /* reset timer */
}

/* loc_15B46: */
void MoveSpikes_Retract(void)
{
	w16(a0 + spikes_retract_offset, r16(a0 + spikes_retract_offset) + 0x800); /* add 8 pixels to offset */
	if (r16(a0 + spikes_retract_offset) < 0x2000) /* is offset the width of one spike block (32 pixels)? */
		return;                                    /* if not, branch */
	w16(a0 + spikes_retract_offset, 0x2000);
	w16(a0 + spikes_retract_state, 1); /* switch state */
	w16(a0 + spikes_retract_timer, 60); /* reset timer */
}
