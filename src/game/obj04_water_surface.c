/*
 * Object 04 - Surface of the water - water surface
 * s2.asm: Obj04 .. Obj04_Action2, BranchTo_JmpTo10_DisplaySprite.
 */
#include "s2.h"

/* FIX: water_surface_p2_pause - The water surface only freezes its animation when player 1 pauses, not player 2 */
/* FIX: water_surface_paused_frame - The water surface keeps animating while the game is paused, showing the wrong frame */

void Obj04(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj04_Index + EXT16(W(d0))));
	/* off_208EA: Obj04_Index */
	switch (W(d0)) {
	case 0: Obj04_Init(); break;
	case 2: Obj04_Action(); break;
	case 4: Obj04_Action2(); break;
	default: not_yet_fatal("Obj04: routine outside Obj04_Index");
	}
}

/* loc_208F0: Obj04_Main: */
void Obj04_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2); /* => Obj04_Action */
	w32(a0 + mappings, Obj04_MapUnc_20A0E);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_WaterSurface, 0, 1));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + width_pixels, 256 / 2);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	if (r8(Current_Zone) != aquatic_ruin_zone) {
		Obj04_Action();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2); /* Obj04_Action2 */
	/* (an 'if 0' block here would use palette line 2 instead of Sonic's) */
	w32(a0 + mappings, Obj04_MapUnc_20AFE);
	Obj04_Action2();
}

/* loc_20930: */
void Obj04_Action(void)
{
	SETW(d1, r16(Water_Level_1));
	w16(a0 + y_pos, W(d1));
	if (r8(a0 + objoff_32) != 0)
		goto Obj04_Animate;
	if (fix.water_surface_p2_pause) {
		SETB(d0, r8(Ctrl_1_Press)); /* is Start button pressed? */
		SETB(d0, B(d0) | r8(Ctrl_2_Press)); /* (either player) */
		SETB(d0, B(d0) & button_start_mask);
		if (B(d0) == 0)
			goto loc_20962; /* if not, branch */
	} else {
		/* This only checks player 1, causing the water to look weird if
		 * player 2 pauses the game instead. */
		if (!(r8(Ctrl_1_Press) & (1 << button_start))) /* is Start button pressed? */
			goto loc_20962; /* if not, branch */
	}
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 3); /* use different frames */
	w8(a0 + objoff_32, 1); /* stop animation */
	goto Obj04_Display;

/* loc_20952: */
Obj04_Animate:
	if (r16(Game_paused) != 0) /* is the game paused? */
		goto Obj04_Display; /* if yes, branch */
	w8(a0 + objoff_32, 0); /* resume animation */
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) - 3); /* use normal frames */

loc_20962:
	/* Without the fix, Obj04_Display is here. This code should be skipped
	 * when the game is paused, but is isn't. This causes the wrong sprite to
	 * display when the game is paused. */
	a1 = Anim_obj04;
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));
	w8(a0 + mapping_frame, r8(a1 + EXT16(W(d1))));
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
	w8(a0 + anim_frame, r8(a0 + anim_frame) & 0x3F);
	DisplaySprite(); /* JmpTo10_DisplaySprite */
	return;

Obj04_Display:
	if (!fix.water_surface_paused_frame)
		goto loc_20962;
	DisplaySprite(); /* JmpTo10_DisplaySprite */
}

/* loc_209C2: */
void Obj04_Action2(void)
{
	SETW(d1, r16(Water_Level_1));
	w16(a0 + y_pos, W(d1));
	if (r8(a0 + objoff_32) != 0)
		goto Obj04_Animate2;
	if (fix.water_surface_p2_pause) {
		SETB(d0, r8(Ctrl_1_Press)); /* is Start button pressed? */
		SETB(d0, B(d0) | r8(Ctrl_2_Press)); /* (either player) */
		SETB(d0, B(d0) & button_start_mask);
		if (B(d0) == 0)
			goto loc_209F4; /* if not, branch */
	} else {
		/* This only checks player 1, causing the water to look weird if
		 * player 2 pauses the game instead. */
		if (!(r8(Ctrl_1_Press) & (1 << button_start))) /* is Start button pressed? */
			goto loc_209F4; /* if not, branch */
	}
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 2); /* use different frames */
	w8(a0 + objoff_32, 1); /* stop animation */
	goto BranchTo_JmpTo10_DisplaySprite;

/* loc_209E4: */
Obj04_Animate2:
	if (r16(Game_paused) != 0) /* is the game paused? */
		goto BranchTo_JmpTo10_DisplaySprite; /* if yes, branch */
	w8(a0 + objoff_32, 0); /* resume animation */
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) - 2); /* use normal frames */

loc_209F4:
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		goto BranchTo_JmpTo10_DisplaySprite;
	w8(a0 + anim_frame_duration, 5);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) + 1);
	w8(a0 + mapping_frame, r8(a0 + mapping_frame) & 1);

BranchTo_JmpTo10_DisplaySprite:
	DisplaySprite(); /* JmpTo10_DisplaySprite */
}
