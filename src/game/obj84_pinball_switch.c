/*
 * Object 84 - Pinball mode enable/disable
 * (used in Casino Night Zone to determine when Sonic should stay in a ball)
 * s2.asm: Obj84 (Sprite_2115C) .. Obj84_MainY_Alt, loc_212C4.
 */
#include "s2.h"

/* FIX: pinball_switch_flying_tails - Vertical pinball-mode switches act on AI Tails while he is flying */

static void Obj84_MainX_Character(void);
static void Obj84_MainY_Character(void);

/* Sprite_2115C: */
void Obj84(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj84_Index + EXT16(W(d0))));
	/* off_21170: Obj84_States: Obj84_Index */
	switch (W(d0)) {
	case 0: Obj84_Init(); break;
	case 2: Obj84_MainX(); break;
	case 4: Obj84_MainY(); break;
	default: not_yet_fatal("Obj84: routine outside Obj84_Index");
	}
	MarkObjGone3();
}

/* loc_21176: */
void Obj84_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj84_MainX */
	w32(a0 + mappings, Obj03_MapUnc_1FFB8);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Ring, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 32 / 2);
	w8(a0 + priority, 5);
	SETB(d0, r8(a0 + subtype));
	if (!(d0 & (1 << 2))) {
		Obj84_Init_CheckX();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj84_MainY */
	SETW(d0, W(d0) & 7);
	w8(a0 + mapping_frame, B(d0));
	SETW(d0, W(d0) & 3);
	SETW(d0, W(d0) + W(d0));
	w16(a0 + objoff_32, r16(word_211E8 + EXT16(W(d0))));
	SETW(d1, r16(a0 + y_pos));
	a1 = MainCharacter; /* a1=character */
	if (W(d1) < r16(a1 + y_pos))
		w8(a0 + objoff_34, 1);
	/* + */
	a1 = Sidekick; /* a1=character */
	if (W(d1) < r16(a1 + y_pos))
		w8(a0 + objoff_35, 1);
	/* + */
	Obj84_MainY();
}

/* loc_211F0: */
void Obj84_Init_CheckX(void)
{
	SETW(d0, W(d0) & 3);
	w8(a0 + mapping_frame, B(d0));
	SETW(d0, W(d0) + W(d0));
	w16(a0 + objoff_32, r16(word_211E8 + EXT16(W(d0))));
	SETW(d1, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	if (W(d1) < r16(a1 + x_pos))
		w8(a0 + objoff_34, 1);
	/* + */
	a1 = Sidekick; /* a1=character */
	if (W(d1) < r16(a1 + x_pos))
		w8(a0 + objoff_35, 1);
	Obj84_MainX();
}

/* loc_21224: */
void Obj84_MainX(void)
{
	if (r16(Debug_placement_mode) != 0)
		return;
	SETW(d1, r16(a0 + x_pos));
	a2 = a0 + objoff_34; /* a2=object */
	a1 = MainCharacter; /* a1=character */
	Obj84_MainX_Character();
	a1 = Sidekick; /* a1=character */
	if (r16(Tails_CPU_routine) == 4) /* TailsCPU_Flying */
		return;
	Obj84_MainX_Character();
}

/* the '+' after Obj84_MainX, reached by bsr and by falling through */
static void Obj84_MainX_Character(void)
{
	u8 flag = r8(a2);
	a2 += 1;
	if (flag != 0) {
		Obj84_MainX_Alt();
		return;
	}
	if (W(d1) > r16(a1 + x_pos))
		return;
	w8(a2 - 1, 1);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + objoff_32));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + y_pos));
	if (W(d4) < W(d2))
		return;
	if (W(d4) >= W(d3))
		return;
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip))) {
		w8(a1 + pinball_mode, 1); /* enable must-roll "pinball mode" */
		loc_212C4();
		return;
	}
	/* + */
	w8(a1 + pinball_mode, 0); /* disable pinball mode */
	/* return_21284: */
}

/* loc_21286: */
void Obj84_MainX_Alt(void)
{
	if (W(d1) <= r16(a1 + x_pos))
		return;
	w8(a2 - 1, 0);
	SETW(d2, r16(a0 + y_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + objoff_32));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + y_pos));
	if (W(d4) < W(d2))
		return;
	if (W(d4) >= W(d3))
		return;
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip)) {
		w8(a1 + pinball_mode, 1);
		loc_212C4();
		return;
	}
	/* + */
	w8(a1 + pinball_mode, 0);
}

void loc_212C4(void)
{
	if (r8(a1 + status) & (1 << status_player_rolling))
		return;
	/* + */
	w8(a1 + status, r8(a1 + status) | 1 << status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	w16(a1 + y_pos, r16(a1 + y_pos) + 5);
	SETW(d0, SndID_Roll);
	PlaySound();
}

/* loc_212F6: */
void Obj84_MainY(void)
{
	if (r16(Debug_placement_mode) != 0)
		return;
	SETW(d1, r16(a0 + y_pos));
	a2 = a0 + objoff_34; /* a2=object */
	a1 = MainCharacter; /* a1=character */
	Obj84_MainY_Character();
	a1 = Sidekick; /* a1=character */
	if (fix.pinball_switch_flying_tails) {
		/* AI Tails can behave rather strangely if he happens to be flying
		 * into an autoroll object, most visible in Casino Night. */
		if (r16(Tails_CPU_routine) == 4) /* TailsCPU_Flying */
			return;
	}
	Obj84_MainY_Character();
}

/* the '+' after Obj84_MainY, reached by bsr and by falling through */
static void Obj84_MainY_Character(void)
{
	u8 flag = r8(a2);
	a2 += 1;
	if (flag != 0) {
		Obj84_MainY_Alt();
		return;
	}
	if (W(d1) > r16(a1 + y_pos))
		return;
	w8(a2 - 1, 1);
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + objoff_32));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + x_pos));
	if (W(d4) < W(d2))
		return;
	if (W(d4) >= W(d3))
		return;
	if (!(r8(a0 + render_flags) & (1 << render_flags_x_flip))) {
		w8(a1 + pinball_mode, 1);
		loc_212C4();
		return;
	}
	/* + */
	w8(a1 + pinball_mode, 0);
	/* return_21350: */
}

/* loc_21352: */
void Obj84_MainY_Alt(void)
{
	if (W(d1) <= r16(a1 + y_pos))
		return;
	w8(a2 - 1, 0);
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, W(d2));
	SETW(d4, r16(a0 + objoff_32));
	SETW(d2, W(d2) - W(d4));
	SETW(d3, W(d3) + W(d4));
	SETW(d4, r16(a1 + x_pos));
	if (W(d4) < W(d2))
		return;
	if (W(d4) >= W(d3))
		return;
	if (r8(a0 + render_flags) & (1 << render_flags_x_flip)) {
		w8(a1 + pinball_mode, 1);
		loc_212C4();
		return;
	}
	/* + */
	w8(a1 + pinball_mode, 0);
}
