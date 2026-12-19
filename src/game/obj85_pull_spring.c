/*
 * Object 85 - Spring from CNZ that you hold jump on to pull back further.
 * s2.asm: Obj85 (Sprite_2AB84) .. loc_2B068.
 */
#include "s2.h"

#define BTST_B(addr, bit) ((r8(addr) >> ((bit) & 7)) & 1)
#define BSET_B(addr, bit) w8((addr), r8(addr) | (u8)(1 << ((bit) & 7)))
#define BCLR_B(addr, bit) w8((addr), r8(addr) & (u8)~(1 << ((bit) & 7)))

/* Sprite_2AB84: */
void Obj85(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj85_Index + EXT16(W(d0))));
	/* off_2ABCE: Obj85_Index */
	switch (W(d0)) {
	case 0: Obj85_Init(); break;
	case 2: Obj85_Up(); break;
	case 4: Obj85_Diagonal(); break;
	default: not_yet_fatal("Obj85: routine outside Obj85_Index");
	}
	SETW(d0, object_display_list_size * 4);
	if (r16(Two_player_mode) != 0) {
		DisplaySprite3();
		return;
	}
	/* + */
	SETW(d1, r16(a0 + x_pos));
	SETW(d1, W(d1) & 0xFF80);
	SETW(d1, W(d1) - r16(Camera_X_pos_coarse));
	if (W(d1) <= 0x280) {
		DisplaySprite3();
		return;
	}
	/* + */
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0)
		BCLR_B(a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0)), 7);
	/* BranchTo_JmpTo43_DeleteObject: */
	DeleteObject();
}

/* loc_2ABD4: */
void Obj85_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w32(a0 + mappings, Obj85_MapUnc_2B07E);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZVertPlunger, 0, 0));
	if (r8(a0 + subtype) != 0) {
		w32(a0 + mappings, Obj85_MapUnc_2B0EC);
		w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_CNZDiagPlunger, 0, 0));
	}
	/* + */
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_multi_sprite);
	w8(a0 + mainspr_mapframe, 1);
	if (r8(a0 + subtype) == 0) {
		Obj85_Init_Up();
		return;
	}
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + mainspr_width, 64 / 2);
	w8(a0 + width_pixels, 48 / 2);
	w16(a0 + objoff_2E, r16(a0 + x_pos));
	w16(a0 + objoff_34, r16(a0 + y_pos));
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	SETW(d3, W(d3) + 0);
	w8(a0 + mainspr_childsprites, 1);
	a2 = a0 + subspr_data;
	w16(a2, W(d2)); /* sub2_x_pos */
	a2 += 2;
	w16(a2, W(d3)); /* sub2_y_pos */
	a2 += 2;
	w16(a2, 2); /* sub2_mapframe */
	a2 += 2;
	Obj85_Diagonal();
}

/* loc_2AC54: */
void Obj85_Init_Up(void)
{
	w8(a0 + mainspr_width, 48 / 2);
	w8(a0 + width_pixels, 48 / 2);
	w16(a0 + objoff_34, r16(a0 + y_pos));
	SETW(d2, r16(a0 + x_pos));
	SETW(d3, r16(a0 + y_pos));
	SETW(d3, W(d3) + 0x20);
	w8(a0 + mainspr_childsprites, 1);
	a2 = a0 + subspr_data;
	w16(a2, W(d2)); /* sub2_x_pos */
	a2 += 2;
	w16(a2, W(d3)); /* sub2_y_pos */
	a2 += 2;
	w16(a2, 2); /* sub2_mapframe */
	a2 += 2;
	Obj85_Up();
}

/* The end of Obj85_Up and Obj85_Diagonal (from tst.w objoff_36(a0)). */
static void Obj85_CheckRelease(void)
{
	if (r16(a0 + objoff_36) == 0) {
		/* loc_2AD14 / loc_2AEF4: */
		bool borrow;
		w8(a0 + mainspr_mapframe, 1);
		borrow = r16(a0 + objoff_38) < 4;
		w16(a0 + objoff_38, r16(a0 + objoff_38) - 4);
		if (!borrow)
			return;
		w16(a0 + objoff_38, 0);
		return;
	}
	if (r16(a0 + objoff_38) == 0)
		return;
	d0 = 0;
	if (r8(a0 + objoff_36) == 1)
		SETW(d0, W(d0) | r16(Ctrl_1_Logical));
	/* + */
	if (r8(a0 + objoff_37) == 1)
		SETW(d0, W(d0) | r16(Ctrl_2));
	/* + */
	SETW(d0, W(d0) & (button_B_mask | button_C_mask | button_A_mask) << 8);
	if (W(d0) != 0)
		return;
	w16(a0 + objoff_36, 0x202);
}

/* loc_2AC84: */
void Obj85_Up(void)
{
	w8(a0 + objoff_3A, 0);
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) + r16(a0 + objoff_38));
	w16(a0 + y_pos, W(d0));
	w8(a0 + sub2_mapframe, 2);
	if (r16(a0 + objoff_38) >= 0x10)
		w8(a0 + sub2_mapframe, 3);
	/* + */
	SETW(d1, 0x23);
	SETW(d2, 0x20);
	SETW(d3, 0x1D);
	SETW(d4, r16(a0 + x_pos));
	a2 = a0 + objoff_36;
	a1 = MainCharacter; /* a1=character */
	SETW(d5, r16(Ctrl_1_Logical));
	d6 = p1_standing_bit;
	{
		u32 s1 = d1, s2 = d2, s3 = d3, s4 = d4; /* movem.l d1-d4,-(sp) */
		loc_2AD26();
		d1 = s1; d2 = s2; d3 = s3; d4 = s4; /* movem.l (sp)+,d1-d4 */
	}
	a1 = Sidekick; /* a1=character */
	a2 += 1;
	SETW(d5, r16(Ctrl_2));
	d6 = p2_standing_bit;
	loc_2AD26();
	Obj85_CheckRelease();
}

void loc_2AD26(void)
{
	SETB(d0, r8(a2));
	if (B(d0) != 0)
		goto loc_2AD7A;

loc_2AD2A:
	if (r16(Debug_placement_mode) != 0)
		return;
	if ((s16)r16(a1 + y_vel) < 0)
		return;
	SolidObject_Always_SingleCharacter();
	if (!BTST_B(a0 + status, d6))
		return;
	w8(a1 + obj_control, 0x81);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	BSET_B(a1 + status, status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	w8(a2, r8(a2) + 1);
	/* return_2AD78: */
	return;

loc_2AD7A:
	/* gameRevision>0 */
	if (r8(a1 + routine) >= 4)
		return;
	SETB(d0, B(d0) - 1);
	if (B(d0) != 0)
		goto loc_2AE0C;
	if (!(r8(a1 + render_flags) & (1 << render_flags_on_screen))) {
		BCLR_B(a0 + status, d6);
		BSET_B(a1 + status, status_player_in_air);
		BCLR_B(a1 + status, status_player_on_object);
		w8(a1 + routine, 2);
		w8(a1 + obj_control, 0);
		w8(a2, 0);
		return;
	}

	/* loc_2ADB0: */
	SETW(d5, W(d5) & (button_B_mask | button_C_mask | button_A_mask) << 8);
	if (W(d5) == 0)
		goto loc_2ADFE;
	if (r8(a0 + objoff_3A) != 0)
		goto loc_2ADFE;
	w8(a0 + objoff_3A, 1);
	w8(a0 + objoff_32, r8(a0 + objoff_32) - 1);
	if ((s8)r8(a0 + objoff_32) < 0) {
		w8(a0 + objoff_32, 3);
		if (r16(a0 + objoff_38) != 0x20)
			w16(a0 + objoff_38, r16(a0 + objoff_38) + 1);
	}

	/* loc_2ADDA: */
	w8(a0 + objoff_33, r8(a0 + objoff_33) - 1);
	if ((s8)r8(a0 + objoff_33) >= 0)
		goto loc_2ADF8;
	SETW(d0, r16(a0 + objoff_38));
	SETW(d0, W(d0) - 0x20);
	SETW(d0, -W(d0));
	SETW(d0, W(d0) >> 1);
	w8(a0 + objoff_33, B(d0));
	w8(a0 + mainspr_mapframe, r8(a0 + mainspr_mapframe) ^ (1 << 2));
	goto loc_2ADFE;

loc_2ADF8:
	w8(a0 + mainspr_mapframe, 1);

loc_2ADFE:
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - 0x2E);
	w16(a1 + y_pos, W(d0));
	return;

loc_2AE0C:
	w8(a2, 0);
	{
		bool was_set = BTST_B(a0 + status, d6);
		BCLR_B(a0 + status, d6);
		if (!was_set)
			goto loc_2AD2A;
	}
	SETW(d0, r16(a0 + objoff_38));
	SETW(d0, W(d0) + 0x10);
	SETW(d0, W(d0) << 7);
	SETW(d0, -W(d0));
	w16(a1 + y_vel, W(d0));
	w16(a1 + x_vel, 0);
	w16(a1 + inertia, 0x800);
	BSET_B(a1 + status, status_player_in_air);
	BCLR_B(a1 + status, status_player_on_object);
	w8(a1 + routine, 2);
	w8(a1 + obj_control, 0);
	SETW(d0, SndID_CNZLaunch);
	PlaySound();
}

/* loc_2AE56: */
void Obj85_Diagonal(void)
{
	w8(a0 + objoff_3A, 0);
	SETW(d1, r16(a0 + objoff_38));
	SETW(d1, W(d1) >> 1);
	SETW(d0, r16(a0 + objoff_2E));
	SETW(d0, W(d0) - W(d1));
	w16(a0 + x_pos, W(d0));
	SETW(d0, r16(a0 + objoff_34));
	SETW(d0, W(d0) + W(d1));
	w16(a0 + y_pos, W(d0));
	w8(a0 + sub2_mapframe, 2);
	if (r16(a0 + objoff_38) >= 0x10)
		w8(a0 + sub2_mapframe, 3);
	/* + */
	SETW(d1, 0x23);
	SETW(d2, 8);
	SETW(d3, 5);
	SETW(d4, r16(a0 + x_pos));
	a2 = a0 + objoff_36;
	a1 = MainCharacter; /* a1=character */
	SETW(d5, r16(Ctrl_1_Logical));
	d6 = p1_standing_bit;
	{
		u32 s1 = d1, s2 = d2, s3 = d3, s4 = d4; /* movem.l d1-d4,-(sp) */
		loc_2AF06();
		d1 = s1; d2 = s2; d3 = s3; d4 = s4; /* movem.l (sp)+,d1-d4 */
	}
	a1 = Sidekick; /* a1=character */
	a2 += 1;
	SETW(d5, r16(Ctrl_2));
	d6 = p2_standing_bit;
	loc_2AF06();
	Obj85_CheckRelease();
}

void loc_2AF06(void)
{
	SETB(d0, r8(a2));
	if (B(d0) != 0)
		goto loc_2AF7A;
	if (r16(Debug_placement_mode) != 0)
		return;
	if ((s16)r16(a1 + y_vel) < 0)
		return;
	SolidObject_Always_SingleCharacter();
	if (!BTST_B(a0 + status, d6)) {
		SETB(d0, B(d6));
		SETB(d0, B(d0) + pushing_bit_delta);
		if (!BTST_B(a0 + status, d0))
			return;
		BSET_B(a0 + status, d6);
	}

	/* loc_2AF2E: */
	w8(a1 + obj_control, 0x81);
	w16(a1 + x_pos, r16(a0 + x_pos));
	w16(a1 + x_pos, r16(a1 + x_pos) + 0x13);
	w16(a1 + y_pos, r16(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) - 0x13);
	w16(a1 + x_vel, 0);
	w16(a1 + y_vel, 0);
	w16(a1 + inertia, 0);
	BSET_B(a1 + status, status_player_rolling);
	w8(a1 + y_radius, 28 / 2);
	w8(a1 + x_radius, 14 / 2);
	w8(a1 + anim, AniIDSonAni_Roll);
	w8(a2, r8(a2) + 1);
	/* return_2AF78: */
	return;

loc_2AF7A:
	/* gameRevision>0 */
	if (r8(a1 + routine) >= 4)
		return;
	SETB(d0, B(d0) - 1);
	if (B(d0) != 0)
		goto loc_2B018;
	if (!(r8(a1 + render_flags) & (1 << render_flags_on_screen))) {
		BCLR_B(a0 + status, d6);
		BSET_B(a1 + status, status_player_in_air);
		BCLR_B(a1 + status, status_player_on_object);
		w8(a1 + routine, 2);
		w8(a1 + obj_control, 0);
		w8(a2, 0);
		return;
	}

	/* loc_2AFB0: */
	SETW(d5, W(d5) & (button_B_mask | button_C_mask | button_A_mask) << 8);
	if (W(d5) == 0)
		goto loc_2AFFE;
	if (r8(a0 + objoff_3A) != 0)
		goto loc_2AFFE;
	w8(a0 + objoff_3A, 1);
	w8(a0 + objoff_32, r8(a0 + objoff_32) - 1);
	if ((s8)r8(a0 + objoff_32) < 0) {
		w8(a0 + objoff_32, 3);
		if (r16(a0 + objoff_38) != 0x1C)
			w16(a0 + objoff_38, r16(a0 + objoff_38) + 1);
	}

	/* loc_2AFDA: */
	w8(a0 + objoff_33, r8(a0 + objoff_33) - 1);
	if ((s8)r8(a0 + objoff_33) >= 0)
		goto loc_2AFF8;
	SETW(d0, r16(a0 + objoff_38));
	SETW(d0, W(d0) - 0x1C);
	SETW(d0, -W(d0));
	SETW(d0, W(d0) >> 1);
	w8(a0 + objoff_33, B(d0));
	w8(a0 + mainspr_mapframe, r8(a0 + mainspr_mapframe) ^ (1 << 2));
	goto loc_2AFFE;

loc_2AFF8:
	w8(a0 + mainspr_mapframe, 1);

loc_2AFFE:
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) + 0x13);
	w16(a1 + x_pos, W(d0));
	SETW(d0, r16(a0 + y_pos));
	SETW(d0, W(d0) - 0x13);
	w16(a1 + y_pos, W(d0));
	return;

loc_2B018:
	w8(a2, 0);
	{
		bool was_set = BTST_B(a0 + status, d6);
		BCLR_B(a0 + status, d6);
		if (!was_set)
			return; /* return_2AF78 */
	}
	SETW(d0, r16(a0 + objoff_38));
	SETW(d0, W(d0) + 4);
	SETW(d0, W(d0) << 7);
	w16(a1 + x_vel, W(d0));
	SETW(d0, -W(d0));
	w16(a1 + y_vel, W(d0));
	w16(a1 + inertia, 0x800);
	BSET_B(a1 + status, status_player_in_air);
	BCLR_B(a1 + status, status_player_on_object);
	if ((s8)r8(a0 + subtype) < 0) {
		SETW(d0, -W(d0));
		w16(a1 + inertia, W(d0));
		BCLR_B(a1 + status, status_player_x_flip);
		BCLR_B(a1 + status, status_player_in_air);
		w8(a1 + angle, (u8)-0x20);
	}

	/* loc_2B068: */
	w8(a1 + routine, 2);
	w8(a1 + obj_control, 0);
	SETW(d0, SndID_CNZLaunch);
	PlaySound();
}
