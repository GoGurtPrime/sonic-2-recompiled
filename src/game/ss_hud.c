/*
 * Special stage: the HUD objects, the start banner, and the per-act setup.
 * s2.asm: Obj5E, Obj5F, Obj87, SSSetGeometryOffsets, SSStartNewAct,
 * SSInitPalAndData.
 */
#include "s2.h"

/* FIX: ss_hud_sprite_layer - The special stage HUD objects are multi-sprite objects that use 'priority', which their sub-sprite data overwrites, so they display on the wrong layer */
/* FIX: ss_ring_req_bcd - The special stage ring requirement's decimal conversion is limited to 299 rings */

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

static void bset(u32 address, int bit)
{
	w8(address, r8(address) | (1 << bit));
}

/* Multi-sprite objects cannot use the 'priority' SST value, so they
 * must use 'DisplaySprite3' instead of 'DisplaySprite'.
 * This object's 'priority' is overwritten by 'sub3_y_pos', causing it
 * to display on the wrong layer. */
static void DisplayMultiSprite(void)
{
	if (fix.ss_hud_sprite_layer) {
		SETW(d0, object_display_list_size * 0);
		DisplaySprite3();
	} else {
		DisplaySprite();
	}
}

/* ----------------------------------------------------------------------------
 * Object 5E - HUD from Special Stage
 * ---------------------------------------------------------------------------- */
void Obj5E(void)
{
	SETB(d0, r8(a0 + routine));
	if (B(d0) != 0) {
		/* See below. */
		DisplayMultiSprite();
		return;
	}
	w32(a0 + mappings, Obj5E_MapUnc_7070);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialHUD, 0, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	if (!fix.ss_hud_sprite_layer) {
		/* Multi-sprite objects cannot use the 'priority' SST as it is
		 * overwritten by 'sub3_y_pos'. */
		w8(a0 + priority, 0);
	}
	w8(a0 + routine, 1);
	bset(a0 + render_flags, render_flags_multi_sprite);
	d1 = 0;
	if (r8(SS_2p_Flag) != 0) {
		SETW(d1, W(d1) + 6);
		if (r8(Graphics_Flags) & 0x80)
			SETW(d1, W(d1) + 1);
	} else {
		SETW(d1, r16(Player_mode));
		SETW(d1, W(d1) & 3);
		if (r8(Graphics_Flags) & 0x80)
			SETW(d1, W(d1) + 3); /* set special stage Tails name to "TAILS" instead of MILES */
	}
	SETW(d1, W(d1) + W(d1));
	d2 = 0;
	d3 = 0;
	a1 = SSHUDLayout;
	a2 = a0 + subspr_data;
	a1 += EXT16(r16(a1 + EXT16(W(d1))));
	SETB(d3, r8(a1));
	a1 += 1;
	w8(a0 + mainspr_childsprites, B(d3));
	SETW(d3, W(d3) - 1);
	d0 = 0;
	SETB(d0, r8(a1));
	a1 += 1;

	do {
		w16(a2 + EXT16(W(d2)), W(d0));
		w8(a2 + EXT16(W(d2)) + sub2_mapframe - sub2_x_pos, r8(a1)); /* sub2_mapframe */
		a1 += 1;
		SETW(d2, W(d2) + next_subspr);
	} while (dbf(&d3));
}

/* ----------------------------------------------------------------------------
 * Object 5F - Start banner/"Ending controller" from Special Stage
 * ---------------------------------------------------------------------------- */
void loc_710A(void);
void Obj5F_Init(void);
void Obj5F_Main(void);
void loc_71B4(void);
void loc_7218(void);

void Obj5F(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj5F_Index + W(d0)));
	switch (W(d0)) {
	case 0: Obj5F_Init(); break;
	case 2: Obj5F_Main(); break;
	case 4: loc_71B4(); break;
	case 6: loc_710A(); break;
	case 8: break; /* return_723E */
	case 0xA: loc_7218(); break;
	default: not_yet_fatal("Obj5F: invalid routine"); break;
	}
}

void loc_710A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + angle));
	CalcSine();
	d0 = (u32)((s32)(s16)W(d0) * (s16)r16(a0 + objoff_14));
	d1 = (u32)((s32)(s16)W(d1) * (s16)r16(a0 + objoff_14));
	SETW(d0, (s16)W(d0) >> 8);
	SETW(d1, (s16)W(d1) >> 8);
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d1));
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d0));
	if ((s16)r16(a0 + x_pos) < 0) {
		DeleteObject();
		return;
	}
	if ((s16)r16(a0 + x_pos) > 0x100) {
		DeleteObject();
		return;
	}
	if ((s16)r16(a0 + y_pos) < 0) {
		DeleteObject();
		return;
	}
	DisplaySprite();
}

/* loc_714A: */
void Obj5F_Init(void)
{
	if (r8(SS_2p_Flag) != 0) {
		SETW(d0, 8);
		Obj5A_PrintPhrase();
	}
	w16(a0 + x_pos, 0x80);
	w16(a0 + y_pos, (u16)-0x40);
	w16(a0 + y_vel, 0x100);
	w32(a0 + mappings, Obj5F_MapUnc_7240);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialStart, 0, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 1);
	w8(a0 + routine, 2);
	Obj5F_Main();
}

/* loc_718A: */
void Obj5F_Main(void)
{
	ObjectMove();
	if ((s16)r16(a0 + y_pos) < 0x48) {
		DisplaySprite();
		return;
	}
	w16(a0 + y_vel, 0);
	w16(a0 + y_pos, 0x48);
	w8(a0 + routine, 4);
	w8(a0 + objoff_2A, 0xF);
	DisplaySprite();
}

void loc_71B4(void)
{
	w8(a0 + objoff_2A, r8(a0 + objoff_2A) - 1);
	if (r8(a0 + objoff_2A) != 0) {
		DisplaySprite();
		return;
	}
	d6 = 6;

	a2 = Obj5F_MapUnc_7240_frame2;

	d3 = 2;
	w16(a0 + objoff_14, 8);
	w8(a0 + routine, 6);

	do {
		if (SSAllocateObject()) {
			d0 = 0;

			SETW(d1, bytesToLcnt(object_size));

			do {
				w32(a1 + EXT16(W(d0)), r32(a0 + EXT16(W(d0))));
				SETW(d0, W(d0) + 4);
			} while (dbf(&d1));

			w8(a1 + mapping_frame, B(d3));
			SETW(d3, W(d3) + 1);
			SETW(d2, (u16)-0x28);
			SETW(d1, r16(a2 + 8));
			CalcAngle();
			w8(a1 + angle, B(d0));
			a2 += 0xA;
		}
	} while (dbf(&d6));

	w8(a0 + routine, 0xA);
	w16(a0 + objoff_2A, 0x1E);
}

void loc_7218(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	if (!(r16(a0 + objoff_2A) & 0x8000))
		return;
	if (r8(SS_2p_Flag) != 0) {
		SETW(d0, 0xA);
		Obj5A_PrintPhrase();
	} else {
		Obj5A_CreateRingReqMessage();
	}

	w8(SpecialStage_Started, 0xFF);
	DeleteObject();
}

/* ----------------------------------------------------------------------------
 * Object 87 - Number of rings in Special Stage
 * ---------------------------------------------------------------------------- */
void Obj87_Init(void);
void loc_7480(void);
void loc_753E(void);
void loc_75DE(void);

void Obj87(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + objoff_A));
	SETW(d1, r16(Obj87_Index + W(d0)));
	switch (W(d0)) {
	case 0: Obj87_Init(); break;
	case 2: loc_7480(); break;
	case 4: loc_753E(); break;
	case 6: loc_75DE(); break;
	default: not_yet_fatal("Obj87: invalid routine"); break;
	}
}

/* loc_736C: */
void Obj87_Init(void)
{
	w8(a0 + objoff_A, 2); /* => loc_7480 */
	w32(a0 + mappings, Obj5F_MapUnc_72D2);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialHUD, 2, 0));
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	bset(a0 + render_flags, render_flags_multi_sprite);
	w8(a0 + mainspr_childsprites, 2);
	SETW(d0, 0x20);
	d1 = 0;
	a1 = a0 + subspr_data;
	w16(a1 + sub2_x_pos - subspr_data, 0x48);      /* sub2_x_pos */
	w16(a1 + sub2_y_pos - subspr_data, W(d0));     /* sub2_y_pos */
	w16(a1 + mainspr_height - subspr_data, W(d1)); /* mainspr_height and sub2_mapframe */
	w16(a1 + sub3_x_pos - subspr_data, 0xE0);      /* sub3_x_pos */
	w16(a1 + sub3_y_pos - subspr_data, W(d0));     /* sub3_y_pos */
	w16(a1 + mapping_frame - subspr_data, W(d1));  /* mapping_frame and sub3_mapframe */
	w16(a1 + sub4_y_pos - subspr_data, W(d0));     /* sub4_y_pos */
	w16(a1 + sub5_y_pos - subspr_data, W(d0));     /* sub5_y_pos */
	w16(a1 + sub6_y_pos - subspr_data, W(d0));     /* sub6_y_pos */
	w16(a1 + sub7_y_pos - subspr_data, W(d0));     /* sub7_y_pos */
	if (r8(SS_2p_Flag) == 0) {
		if (r16(Player_mode) != 0) {
			w8(a0 + mainspr_childsprites, r8(a0 + mainspr_childsprites) - 1);
			w16(a1 + sub2_x_pos - subspr_data, 0x94); /* sub2_x_pos */
			return;
		}

		if (!SSAllocateObject())
			return;
		w8(a1 + id, ObjID_SSNumberOfRings); /* load obj87 */
		w8(a1 + objoff_A, 4); /* => loc_753E */
		w32(a1 + mappings, Obj5F_MapUnc_72D2);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialHUD, 2, 0));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		bset(a1 + render_flags, render_flags_multi_sprite);
		w8(a1 + mainspr_childsprites, 1);
		a2 = a1 + subspr_data;
		w16(a2 + sub2_x_pos - subspr_data, 0x80);      /* sub2_x_pos */
		w16(a2 + sub2_y_pos - subspr_data, W(d0));     /* sub2_y_pos */
		w16(a2 + mainspr_height - subspr_data, W(d1)); /* mainspr_height and sub2_mapframe */
		w16(a2 + sub3_y_pos - subspr_data, W(d0));     /* sub3_y_pos */
		w16(a2 + sub4_y_pos - subspr_data, W(d0));     /* sub4_y_pos */
		return;
	}

	if (!SSAllocateObject())
		return;
	w8(a1 + id, ObjID_SSNumberOfRings); /* load obj87 */
	w8(a1 + objoff_A, 6); /* => loc_75DE */
	w32(a1 + mappings, Obj5F_MapUnc_72D2);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_SpecialHUD, 2, 0));
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	bset(a1 + render_flags, render_flags_multi_sprite);
	w8(a1 + mainspr_childsprites, 0);
	a2 = a1 + subspr_data;
	SETW(d0, 0x2C);
	SETW(d1, 0xA);
	w16(a2 + sub2_y_pos - subspr_data, W(d0));        /* sub2_y_pos */
	w16(a2 + mainspr_height - subspr_data, W(d1));    /* mainspr_height and sub2_mapframe */
	w16(a2 + sub3_y_pos - subspr_data, W(d0));        /* sub3_y_pos */
	w16(a2 + mapping_frame - subspr_data, W(d1));     /* mapping_frame and sub3_mapframe */
	w16(a2 + sub4_y_pos - subspr_data, W(d0));        /* sub4_y_pos */
	w16(a2 + sub4_mapframe - 1 - subspr_data, W(d1)); /* something and sub4_mapframe */
}

void loc_7480(void)
{
	d0 = 0;
	d3 = 0;
	d5 = 0;
	a1 = a0 + sub2_x_pos;
	a2 = a1;
	a2 += sub2_mapframe - sub2_x_pos; /* a2 = sub2_mapframe(a0) */
	if (r16(Player_mode) == 2)
		goto loc_74EA;
	SETB(d0, r8(MainCharacter + ss_rings_hundreds));
	if (B(d0) != 0) {
		SETW(d3, W(d3) + 1);
		w8(a2, B(d0));
		a2 += next_subspr;
	}
	SETB(d0, r8(MainCharacter + ss_rings_tens));
	if (B(d3) != 0 || B(d0) != 0) {
		SETW(d3, W(d3) + 1);
		w8(a2, B(d0));
		a2 += next_subspr;
	}
	SETW(d3, W(d3) + 1);
	w8(a2, r8(MainCharacter + ss_rings_units));
	a2 += next_subspr;
	SETW(d4, W(d3));
	SETW(d4, W(d4) - 1);
	SETW(d1, 0x48);
	if (r16(Player_mode) != 0)
		SETW(d1, W(d1) + 0x54);
	do {
		w16(a1 + EXT16(W(d5)), W(d1));
		SETW(d1, W(d1) + 8);
		SETW(d5, W(d5) + next_subspr);
	} while (dbf(&d4));
	if (r16(Player_mode) == 1)
		goto loc_7536;

loc_74EA:
	d0 = 0;
	d4 = 0;
	SETB(d0, r8(Sidekick + ss_rings_hundreds));
	if (B(d0) != 0) {
		SETW(d4, W(d4) + 1);
		w8(a2, B(d0));
		a2 += next_subspr;
	}
	SETB(d0, r8(Sidekick + ss_rings_tens));
	if (B(d4) != 0 || B(d0) != 0) {
		SETW(d4, W(d4) + 1);
		w8(a2, B(d0));
		a2 += next_subspr;
	}
	w8(a2, r8(Sidekick + ss_rings_units));
	SETW(d4, W(d4) + 1);
	SETW(d3, W(d3) + W(d4));
	SETW(d4, W(d4) - 1);
	SETW(d1, 0xE0);
	if (r16(Player_mode) != 0)
		SETW(d1, W(d1) - 0x44);
	do {
		w16(a1 + EXT16(W(d5)), W(d1));
		SETW(d1, W(d1) + 8);
		SETW(d5, W(d5) + 6);
	} while (dbf(&d4));

loc_7536:
	w8(a0 + mainspr_childsprites, B(d3));
	DisplayMultiSprite();
}

void loc_753E(void)
{
	d0 = 0;
	d1 = 0;
	d2 = 0;
	d3 = 1;
	SETB(d0, r8(MainCharacter + ss_rings_units));
	SETB(d0, B(d0) + r8(Sidekick + ss_rings_units));
	SETB(d1, r8(MainCharacter + ss_rings_tens));
	SETB(d1, B(d1) + r8(Sidekick + ss_rings_tens));
	SETB(d2, r8(MainCharacter + ss_rings_hundreds));
	SETB(d2, B(d2) + r8(Sidekick + ss_rings_hundreds));
	if (B(d0) >= 10) {
		SETW(d1, W(d1) + 1);
		SETB(d0, B(d0) - 10);
	}
	if (B(d1) != 0) {
		if (B(d1) >= 10) {
			SETB(d2, B(d2) + 1);
			SETB(d1, B(d1) - 10);
		}
		SETW(d3, W(d3) + 1);
		if (B(d2) != 0)
			SETW(d3, W(d3) + 1);
	} else {
		if (B(d2) != 0)
			SETW(d3, W(d3) + 2);
	}
	a1 = a0 + subspr_data;
	w8(a0 + mainspr_childsprites, B(d3));
	if ((s8)B(d3) < 2) {
		w16(a1 + sub2_x_pos - subspr_data, 0x80);     /* sub2_x_pos */
		w8(a1 + sub2_mapframe - subspr_data, B(d0));  /* sub2_mapframe */
		DisplayMultiSprite();
		return;
	}
	if (B(d3) == 2) {
		w16(a1 + sub2_x_pos - subspr_data, 0x7C);     /* sub2_x_pos */
		w8(a1 + sub2_mapframe - subspr_data, B(d1));  /* sub2_mapframe */
		w16(a1 + sub3_x_pos - subspr_data, 0x84);     /* sub3_x_pos */
		w8(a1 + sub3_mapframe - subspr_data, B(d0));  /* sub3_mapframe */
		DisplayMultiSprite();
		return;
	}
	w16(a1 + sub2_x_pos - subspr_data, 0x78);    /* sub2_x_pos */
	w8(a1 + sub2_mapframe - subspr_data, B(d2)); /* sub2_mapframe */
	w16(a1 + sub3_x_pos - subspr_data, 0x80);    /* sub3_x_pos */
	w8(a1 + sub3_mapframe - subspr_data, B(d1)); /* sub3_mapframe */
	w16(a1 + sub4_x_pos - subspr_data, 0x88);    /* sub4_x_pos */
	w8(a1 + sub4_mapframe - subspr_data, B(d0)); /* sub4_mapframe */
	DisplayMultiSprite();
}

void loc_75DE(void)
{
	SETB(d0, r8(SS_2P_BCD_Score));
	if (B(d0) == 0)
		return;

	a1 = a0 + sub2_x_pos;
	d2 = 0;
	SETB(d1, B(d0));
	SETB(d0, B(d0) & 0xF0);
	if (B(d0) == 0)
		goto units;
	SETW(d2, W(d2) + 1);
	w16(a1, 0x20); /* sub2_x_pos */
	a1 += next_subspr;
	SETB(d0, B(d0) - 0x10);
	if (B(d0) == 0)
		goto units;
	SETW(d2, W(d2) + 1);
	w16(a1, 0x30); /* sub3_x_pos */
	a1 += next_subspr;
	SETB(d0, B(d0) - 0x10);
	if (B(d0) == 0)
		goto units;
	SETW(d2, W(d2) + 1);
	w16(a1, 0x40); /* sub4_x_pos */
	goto done;

units:
	SETB(d1, B(d1) & 0xF);
	if (B(d1) == 0)
		goto done;
	SETW(d2, W(d2) + 1);
	w16(a1, 0xB8); /* sub?_x_pos */
	a1 += next_subspr;
	SETB(d1, B(d1) - 1);
	if (B(d1) == 0)
		goto done;
	SETW(d2, W(d2) + 1);
	w16(a1, 0xC8); /* sub?_x_pos */
	a1 += next_subspr;
	SETB(d1, B(d1) - 1);
	if (B(d1) == 0)
		goto done;
	SETW(d2, W(d2) + 1);
	w16(a1, 0xD8); /* sub?_x_pos */
done:
	w8(a0 + mainspr_childsprites, B(d2));
	DisplayMultiSprite();
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* sub_7650 */
void SSSetGeometryOffsets(void)
{
	SETB(d0, r8(SSTrack_drawing_index));          /* Get drawing position */
	if (B(d0) != r8(SS_player_anim_frame_timer))  /* Compare to player frame duration */
		return;                                   /* If both are equal, branch */

	d0 = 0;
	SETB(d0, r8(SSTrack_mapping_frame));          /* Get current track mapping frame */
	SETW(d0, W(d0) + W(d0));                      /* Convert to index */
	a2 = SSCurveOffsets + EXT16(W(d0));           /* Load current curve offsets into a2 */
	SETB(d0, r8(a2));                             /* Get x offset */
	a2 += 1;
	if (r8(SSTrack_Orientation) != 0)             /* Is track flipped? */
		SETB(d0, -B(d0));                         /* Change sign of offset */
	SETW(d0, EXT8(B(d0)));                        /* Extend to word */
	SETW(d0, W(d0) + 0x80);                       /* Add 128 (why?) */
	w16(SS_Offset_X, W(d0));                      /* Set X geometry offset */
	SETB(d0, r8(a2));                             /* Get y offset */
	SETW(d0, EXT8(B(d0)));                        /* Extend to word */
	SETW(d0, W(d0) + 0x36);                       /* Add $36 (why?) */
	w16(SS_Offset_Y, W(d0));                      /* Set Y geometry offset */
}

/* ===========================================================================
 * Subroutine to advance to the next act and get an encoded version
 * of the ring requirements.
 * Output:
 * 	d0, d1: Binary coded decimal version of ring requirements (maximum of 299 rings)
 * 	d2: Number of digits in the ring requirements - 1 (minimum 2 digits)
 * loc_76FA */
void SSStartNewAct(void)
{
	d1 = 0;
	d2 = 1;
	SETW(d0, r16(Current_Special_StageAndAct));
	SETB(d1, B(d0));
	SETW(d0, W(d0) >> 8);
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d1));
	if (r16(Player_mode) == 0)
		SETB(d1, r8(SpecialStage_RingReq_Team + EXT16(W(d0))));
	else
		SETB(d1, r8(SpecialStage_RingReq_Alone + EXT16(W(d0))));
	w16(SS_Ring_Requirement, W(d1));
	d0 = 0;
	if ((s16)W(d1) >= 100) {
		SETW(d2, W(d2) + 1);
		if (fix.ss_ring_req_bcd) {
			/* The following code does a more complete binary coded decimal conversion: */
			do {
				SETW(d0, W(d0) + 0x100);
				SETW(d1, W(d1) - 100);
			} while ((s16)W(d1) >= 100);
		} else {
			/* This code (the original) is limited to 299 rings: */
			SETW(d1, W(d1) - 100);
			SETW(d0, 0x100);
			if ((s16)W(d1) >= 100) {
				SETW(d1, W(d1) - 100);
				SETW(d0, W(d0) + 0x100);
			}
		}
	}
	/* divu.w #10,d1 (the quotient always fits) */
	d1 = ((d1 % 10) << 16) | ((d1 / 10) & 0xFFFF);
	SETW(d1, W(d1) << 4);
	SETB(d0, B(d0) | B(d1));
	SWAP(d1);
	SETB(d0, B(d0) | B(d1));
	SETW(d1, W(d0));
	w16(Current_Special_StageAndAct, r16(Current_Special_StageAndAct) + 1);
}

/* ||||||||||||||| S U B R O U T I N E ||||||||||||||||||||||||||||||||||||||| */

/* sub_77A2 */
void SSInitPalAndData(void)
{
	w8(Current_Special_Act, 0);
	w8(SpecialStage_LastSegment2, 0xFF);
	w16(Ring_count, 0);
	w16(Ring_count_2P, 0);
	w8(Perfect_rings_flag, 0);
	w8(Got_Emerald, 0);
	w8(SS_Star_color_2, 4);
	a2 = SS2p_RingBuffer;
	d0 = 0;
	for (int i = 0; i < 6; i++) {
		w16(a2, W(d0));
		a2 += 2;
	}
	d0 = PalID_SS;
	PalLoad_ForFade();
	a1 = SpecialStage_Palettes;
	d0 = 0;
	SETB(d0, r8(Current_Special_Stage));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, W(d0));
	if (r8(SS_2p_Flag) != 0 && B(d0) >= 4)
		SETW(d0, W(d0) + 6);
	SETW(d0, r16(a1 + EXT16(W(d0))));
	PalLoad_ForFade();
	a0 = SSRAM_MiscKoz_SpecialObjectLocations;
	a0 += EXT16(r16(a0 + EXT16(W(d1))));
	w32(SS_CurrentLevelObjectLocations, a0);
	a0 = SSRAM_MiscNem_SpecialLevelLayout;
	a0 += EXT16(r16(a0 + EXT16(W(d1))));
	w32(SS_CurrentLevelLayout, a0);
}
