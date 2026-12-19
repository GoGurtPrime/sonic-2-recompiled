/*
 * Building the hardware sprite table from the objects queued for display.
 * s2.asm: BuildSprites .. DrawSprite, BuildSprites_2P .. DrawSprite_2P,
 * ChkObjectVisible, ChkPartiallyVisible.
 */
#include "s2.h"

/* FIX: sprite_table_page_flip - In two-player mode a half-built sprite table can be shown on a lag frame */
/* FIX: multisprite_2p_flip - Multi-sprite objects are not mirrored in two-player mode */

/* RAM that only exists with the page-flipping fix. The disassembly puts the
 * two extra sprite tables in the unused $500 bytes after the underwater
 * palette, and the two flags in the spill area after Sprite_Table. */
#define Sprite_Table_Alternate         (Underwater_palette + palette_line_size * 4)
#define Sprite_Table_P2_Alternate      (Sprite_Table_Alternate + 0x280)
#define Current_sprite_table_page      (Sprite_Table_End)
#define Sprite_table_page_flip_pending (Sprite_Table_End + 1)

#define spriteScreenPositionY2P(pos) (sprite_top_boundary_2p + (pos))

static void BuildSprites_P2(void);
static void BuildSprites_P1_MultiDraw(void);
static void BuildSprites_P2_MultiDraw(void);
static void ChkDrawSprite_2P(void);
static void DrawSprite_2P(void);
static void DrawSprite_2P_Cont(void);

static void BuildSprites_MultiDraw(void);
static void ChkDrawSprite(void);
static void DrawSprite(void);
static void DrawSprite_Cont(void);

/* In a rather overzealous optimisation, this game doesn't check if
 * the sprite limit has been reached every time it processes a sprite
 * piece. Naturally, this leads to the 'Sprite_Table' buffer being
 * overflowed if too many sprites are processed. To mitigate this, the
 * developers placed an $80 byte large spill buffer after
 * 'Sprite_Table', to 'catch' the overflow. Unfortunately, this spill
 * buffer is not big enough to catch all overflow: this oversight is
 * responsible for the famous 'Ashua' bug. To fix this, we'll just
 * undo this optimistaion. Sonic 3 & Knuckles undid this optimistaion
 * too, but heavily optimised the rest of 'BuildSprites' to make up
 * for it. */
#define SPRITE_LIMIT_REACHED() (fix.sprite_table_overflow && B(d5) >= 80)

/* ---------------------------------------------------------------------------
 * Subroutine to convert mappings (etc) to proper Megadrive sprites
 * ---------------------------------------------------------------------------
 * sub_16604: */
void BuildSprites(void)
{
	if (r16(Two_player_mode) != 0) {
		BuildSprites_2P();
		return;
	}
	a2 = Sprite_Table;
	d5 = 0;
	d4 = 0;
	if (r8(Level_started_flag) != 0) {
		BuildHUD();
		BuildRings();
	}
	a4 = Object_Display_Lists;
	d7 = total_object_display_lists - 1; /* 8 priority levels */

/* loc_16628: */
BuildSprites_LevelLoop:
	if (r16(a4) == 0)                /* does this level have any objects? */
		goto BuildSprites_NextLevel; /* if not, check the next one */
	d6 = 2;

/* loc_16630: */
BuildSprites_ObjLoop:
	a0 = EXT16(r16(a4 + EXT16(W(d6)))); /* a0=object */

	/* These are sanity checks, to detect invalid objects which should not
	 * have been queued for display. S3K gets rids of them compeletely,
	 * since they should not be needed and they just slow this code down.
	 * In REV00, it appears that these checks were used for debugging, as
	 * they deliberately crash the console if they detect an invalid object. */
	if (r8(a0 + id) == 0)          /* is this object slot occupied? */
		goto BuildSprites_NextObj; /* if not, check next one */

	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_on_screen) & 0xFF); /* clear on-screen flag */
	SETB(d0, r8(a0 + render_flags));
	SETB(d4, B(d0));
	if (d0 & (1 << render_flags_multi_sprite)) { /* is the multi-draw flag set? */
		BuildSprites_MultiDraw();                /* if it is, branch */
		goto BuildSprites_NextObj;
	}
	SETW(d0, W(d0) & (1 << render_flags_level_fg | 1 << render_flags_level_bg)); /* is this to be positioned by screen coordinates? */
	if (W(d0) == 0)
		goto BuildSprites_ScreenSpaceObj; /* if it is, branch */
	a1 = Camera_X_pos_copy;
	d0 = 0;
	SETB(d0, r8(a0 + width_pixels));
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) - r16(a1));
	SETW(d1, W(d3));
	SETW(d1, W(d1) + W(d0));       /* is the object right edge to the left of the screen? */
	if ((s16)W(d1) < 0)
		goto BuildSprites_NextObj; /* if it is, branch */
	SETW(d1, W(d3));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_width) /* is the object left edge to the right of the screen? */
		goto BuildSprites_NextObj;  /* if it is, branch */
	SETW(d3, W(d3) + spriteScreenPositionX(0));
	if (!(d4 & (1 << render_flags_explicit_height))) /* is the accurate Y check flag set? */
		goto BuildSprites_ApproxYCheck;              /* if not, branch */
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - r16(a1 + 4));
	SETW(d1, W(d2));
	SETW(d1, W(d1) + W(d0));
	if ((s16)W(d1) < 0)
		goto BuildSprites_NextObj; /* if the object is above the screen */
	SETW(d1, W(d2));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_height)
		goto BuildSprites_NextObj; /* if the object is below the screen */
	SETW(d2, W(d2) + spriteScreenPositionY(0));
	goto BuildSprites_DrawSprite;

/* loc_166A6: */
BuildSprites_ScreenSpaceObj:
	SETW(d2, r16(a0 + y_pixel));
	SETW(d3, r16(a0 + x_pixel));
	goto BuildSprites_DrawSprite;

/* loc_166B0: */
BuildSprites_ApproxYCheck:
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - r16(a1 + 4));
	SETW(d2, W(d2) + spriteScreenPositionY(0));
	SETW(d2, W(d2) & 0x7FF);
	if (W(d2) < spriteScreenPositionY(0 - 32)) /* assume Y radius to be 32 pixels */
		goto BuildSprites_NextObj;
	if (W(d2) >= spriteScreenPositionY(screen_height + 32))
		goto BuildSprites_NextObj;

/* loc_166CC: */
BuildSprites_DrawSprite:
	a1 = r32(a0 + mappings);
	d1 = 0;
	if (!(d4 & (1 << render_flags_static_mappings))) { /* is the static mappings flag set? */
		SETB(d1, r8(a0 + mapping_frame));
		SETW(d1, W(d1) + W(d1));
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1));
		a1 += 2;
		SETW(d1, W(d1) - 1); /* get number of pieces */
		if ((s16)W(d1) < 0)
			goto BuildSprites_SetOnScreen; /* if there are 0 pieces, branch */
	}
	DrawSprite(); /* draw the sprite */

BuildSprites_SetOnScreen:
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_on_screen); /* set on-screen flag */

/* loc_166F2: */
BuildSprites_NextObj:
	SETW(d6, W(d6) + 2);       /* load next object */
	w16(a4, r16(a4) - 2);      /* decrement object count */
	if (r16(a4) != 0)
		goto BuildSprites_ObjLoop; /* if there are objects left, repeat */

/* loc_166FA: */
BuildSprites_NextLevel:
	a4 += object_display_list_size; /* load next priority level */
	if (dbf(&d7))
		goto BuildSprites_LevelLoop; /* loop */
	w8(Sprite_count, B(d5));
	/* Terminate the sprite list.
	 * If the sprite list is full, then set the link field of the last
	 * entry to 0. Otherwise, push the next sprite offscreen and set its
	 * link field to 0. You might be thinking why this doesn't just do the
	 * first one no matter what. Well, think about what if the sprite list
	 * was empty: then it would access data before the start of the list. */
	if (B(d5) != 80) {  /* was the sprite limit reached? */
		w32(a2, 0);     /* set link field to 0 */
		return;
	}
	w8(a2 - 5, 0);      /* set link field to 0 */
}

/* loc_1671C: */
static void BuildSprites_MultiDraw(void)
{
	u32 saved_a4 = a4;
	a4 = Camera_X_pos;
	a3 = EXT16(r16(a0 + art_tile));
	a5 = r32(a0 + mappings);
	d0 = 0;

	/* check if object is within X bounds */
	SETB(d0, r8(a0 + mainspr_width)); /* load pixel width */
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) - r16(a4));
	SETW(d1, W(d3));
	SETW(d1, W(d1) + W(d0));
	if ((s16)W(d1) < 0)
		goto BuildSprites_MultiDraw_NextObj;
	SETW(d1, W(d3));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_width)
		goto BuildSprites_MultiDraw_NextObj;
	SETW(d3, W(d3) + spriteScreenPositionX(0));

	/* check if object is within Y bounds */
	if (d4 & (1 << 4)) {
		d0 = 0;
		SETB(d0, r8(a0 + mainspr_height)); /* load pixel height */
		SETW(d2, r16(a0 + y_pos));
		SETW(d2, W(d2) - r16(a4 + 4));
		SETW(d1, W(d2));
		SETW(d1, W(d1) + W(d0));
		if ((s16)W(d1) < 0)
			goto BuildSprites_MultiDraw_NextObj;
		SETW(d1, W(d2));
		SETW(d1, W(d1) - W(d0));
		if ((s16)W(d1) >= screen_height)
			goto BuildSprites_MultiDraw_NextObj;
		SETW(d2, W(d2) + spriteScreenPositionY(0));
	} else {
		SETW(d2, r16(a0 + y_pos));
		SETW(d2, W(d2) - r16(a4 + 4));
		SETW(d2, W(d2) + spriteScreenPositionY(0));
		SETW(d2, W(d2) & 0x7FF);
		if (W(d2) < spriteScreenPositionY(0 - 32))
			goto BuildSprites_MultiDraw_NextObj;
		if (W(d2) >= spriteScreenPositionY(screen_height + 32))
			goto BuildSprites_MultiDraw_NextObj;
	}

	d1 = 0;
	SETB(d1, r8(a0 + mainspr_mapframe)); /* get current frame */
	if (B(d1) != 0) {
		SETW(d1, W(d1) + W(d1));
		a1 = a5;
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1));
		a1 += 2;
		SETW(d1, W(d1) - 1);
		if ((s16)W(d1) >= 0) {
			u16 saved_d4 = W(d4);
			ChkDrawSprite(); /* draw the sprite */
			SETW(d4, saved_d4);
		}
	}
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_on_screen); /* set onscreen flag */
	a6 = a0 + subspr_data;
	d0 = 0;
	SETB(d0, r8(a0 + mainspr_childsprites)); /* get child sprite count */
	{
		bool none = W(d0) == 0;
		SETW(d0, W(d0) - 1); /* if there are 0, go to next object */
		if (none)
			goto BuildSprites_MultiDraw_NextObj;
	}

	do {
		d0 = d0 << 16 | d0 >> 16;
		SETW(d3, r16(a6)); /* get X pos */
		a6 += 2;
		SETW(d3, W(d3) - r16(a4));
		SETW(d3, W(d3) + spriteScreenPositionX(0));
		SETW(d2, r16(a6)); /* get Y pos */
		a6 += 2;
		SETW(d2, W(d2) - r16(a4 + 4));
		SETW(d2, W(d2) + spriteScreenPositionY(0));
		SETW(d2, W(d2) & 0x7FF);
		a6 += 1;
		d1 = 0;
		SETB(d1, r8(a6)); /* get mapping frame */
		a6 += 1;
		SETW(d1, W(d1) + W(d1));
		a1 = a5;
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1));
		a1 += 2;
		SETW(d1, W(d1) - 1);
		if ((s16)W(d1) >= 0) {
			u16 saved_d4 = W(d4);
			ChkDrawSprite();
			SETW(d4, saved_d4);
		}
		d0 = d0 << 16 | d0 >> 16;
	} while (dbf(&d0)); /* repeat for number of child sprites */

/* loc_16804: */
BuildSprites_MultiDraw_NextObj:
	a4 = saved_a4;
}

/* sub_1680A: */
static void ChkDrawSprite(void)
{
	/* (With the sprite limit fix this check has been moved into the loops.) */
	if (!fix.sprite_table_overflow && B(d5) >= 80) /* has the sprite limit been reached? */
		return;                                    /* if it has, return */
	DrawSprite_Cont();
}

/* sub_16812: */
static void DrawSprite(void)
{
	a3 = EXT16(r16(a0 + art_tile));
	if (!fix.sprite_table_overflow && B(d5) >= 80)
		return;
	DrawSprite_Cont();
}

/* loc__1682A: the unflipped loop of DrawSprite_Cont, which BuildHUD also
 * jumps into directly. */
void DrawSprite_Loop(void)
{
	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;         /* set Y pos */
		w8(a2, r8(a1)); a1 += 1; a2 += 1; /* set sprite size */
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;          /* set link field */
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		w16(a2, W(d0)); a2 += 2;         /* set art tile and flags */
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);         /* avoid activating sprite masking */
		w16(a2, W(d0)); a2 += 2;         /* set X pos */
	} while (dbf(&d1));                  /* repeat for next sprite */
	/* return_16852: DrawSprite_Done: */
}

/* loc_1681C: */
static void DrawSprite_Cont(void)
{
	if (d4 & 1) /* is the sprite to be X-flipped? */
		goto DrawSprite_FlipX; /* if it is, branch */
	if (d4 & 2) /* is the sprite to be Y-flipped? */
		goto DrawSprite_FlipY; /* if it is, branch */

	DrawSprite_Loop();
	return;

/* loc_16854: */
DrawSprite_FlipX:
	if (d4 & 2) /* is it to be Y-flipped as well? */
		goto DrawSprite_FlipXY; /* if it is, branch */

	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;
		SETB(d4, r8(a1)); a1 += 1;       /* store size for later use */
		w8(a2, B(d4)); a2 += 1;
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		SETW(d0, W(d0) ^ 0x800);         /* toggle X flip flag */
		w16(a2, W(d0)); a2 += 2;
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, -W(d0));                /* negate X offset */
		SETB(d4, r8(CellOffsets_XFlip + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));         /* subtract sprite size */
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);
		w16(a2, W(d0)); a2 += 2;
	} while (dbf(&d1));
	return;

/* loc_168B4: */
DrawSprite_FlipY:
	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETB(d4, r8(a1));
		SETW(d0, EXT8(B(d0)));
		SETW(d0, -W(d0));
		SETB(d4, r8(CellOffsets_YFlip + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;         /* set Y pos */
		w8(a2, r8(a1)); a1 += 1; a2 += 1; /* set size */
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;          /* set link field */
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		SETW(d0, W(d0) ^ 0x1000);        /* toggle Y flip flag */
		w16(a2, W(d0)); a2 += 2;         /* set art tile and flags */
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);
		w16(a2, W(d0)); a2 += 2;         /* set X pos */
	} while (dbf(&d1));
	return;

/* loc_168FC: */
DrawSprite_FlipXY:
	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETB(d4, r8(a1));
		SETW(d0, EXT8(B(d0)));
		SETW(d0, -W(d0));
		SETB(d4, r8(CellOffsets_YFlip2 + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;
		SETB(d4, r8(a1)); a1 += 1;
		w8(a2, B(d4)); a2 += 1;
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		SETW(d0, W(d0) ^ 0x1800);        /* toggle X and Y flip flags */
		w16(a2, W(d0)); a2 += 2;
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, -W(d0));
		SETB(d4, r8(CellOffsets_XFlip2 + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);
		w16(a2, W(d0)); a2 += 2;
	} while (dbf(&d1));
}

/* ---------------------------------------------------------------------------
 * Subroutine to convert mappings (etc) to proper Megadrive sprites
 * for 2-player (split screen) mode
 * ---------------------------------------------------------------------------
 * loc_1694E: */
void BuildSprites_2P(void)
{
	u16 count; /* the copy of the list's count that the original keeps on the stack */

	if (fix.sprite_table_page_flip) {
		/* Like in Sonic 3, the sprite tables are page-flipped in two-player mode.
		 * This fixes a race-condition where incomplete sprite tables can be uploaded
		 * to the VDP on lag frames, causing corrupted sprites to appear.
		 *
		 * Modify the back buffer. */
		a2 = Sprite_Table;
		if (r8(Current_sprite_table_page) != 0)
			a2 = Sprite_Table_Alternate;
	} else {
		a2 = Sprite_Table;
	}
	d5 = 2;
	d4 = 0;
	w32(a2, 0x1D80F01); a2 += 4; /* mask all sprites */
	w32(a2, 1);         a2 += 4;
	w32(a2, 0x1D80F02); a2 += 4; /* from 216px to 248px */
	w32(a2, 0);         a2 += 4;
	if (r8(Level_started_flag) != 0) {
		BuildHUD_P1();
		BuildRings_P1();
	}
	a4 = Object_Display_Lists;
	d7 = total_object_display_lists - 1;

/* loc_16982: */
BuildSprites_P1_LevelLoop:
	SETW(d0, r16(a4)); /* does this priority level have any objects? */
	if (W(d0) == 0)
		goto BuildSprites_P1_NextLevel; /* if not, check next one */
	count = W(d0);
	d6 = 2;

/* loc_1698C: */
BuildSprites_P1_ObjLoop:
	a0 = EXT16(r16(a4 + EXT16(W(d6)))); /* a0=object */

	/* These is a sanity check, to detect invalid objects which should not
	 * have been queued for display. S3K gets rid of this, since it
	 * should not be needed and it just slows this code down. */
	if (r8(a0 + id) == 0)
		goto BuildSprites_P1_NextObj;

	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_on_screen) & 0xFF);
	SETB(d0, r8(a0 + render_flags));
	SETB(d4, B(d0));
	if (d0 & (1 << render_flags_multi_sprite)) {
		BuildSprites_P1_MultiDraw();
		goto BuildSprites_P1_NextObj;
	}
	SETW(d0, W(d0) & (1 << render_flags_level_fg | 1 << render_flags_level_bg));
	if (W(d0) == 0)
		goto BuildSprites_P1_ScreenSpaceObj;
	a1 = Camera_X_pos;
	d0 = 0;
	SETB(d0, r8(a0 + width_pixels));
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) - r16(a1));
	SETW(d1, W(d3));
	SETW(d1, W(d1) + W(d0));
	if ((s16)W(d1) < 0)
		goto BuildSprites_P1_NextObj;
	SETW(d1, W(d3));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_width)
		goto BuildSprites_P1_NextObj;
	SETW(d3, W(d3) + spriteScreenPositionX(0));
	if (!(d4 & (1 << render_flags_explicit_height)))
		goto BuildSprites_P1_ApproxYCheck;
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - r16(a1 + 4));
	SETW(d1, W(d2));
	SETW(d1, W(d1) + W(d0));
	if ((s16)W(d1) < 0)
		goto BuildSprites_P1_NextObj;
	SETW(d1, W(d2));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_height)
		goto BuildSprites_P1_NextObj;
	SETW(d2, W(d2) + spriteScreenPositionY2P(0));
	goto BuildSprites_P1_DrawSprite;

/* loc_16A00: */
BuildSprites_P1_ScreenSpaceObj:
	SETW(d2, r16(a0 + y_pixel));
	SETW(d3, r16(a0 + x_pixel));
	SETW(d2, W(d2) + spriteScreenPositionY2P(0) - spriteScreenPositionY(0)); /* Rebase from 1p to 2p coordinate space */
	goto BuildSprites_P1_DrawSprite;

/* loc_16A0E: */
BuildSprites_P1_ApproxYCheck:
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - r16(a1 + 4));
	SETW(d2, W(d2) + spriteScreenPositionY(0));
	if (W(d2) < spriteScreenPositionY(0 - 32))
		goto BuildSprites_P1_NextObj;
	if (W(d2) >= spriteScreenPositionY(screen_height + 32))
		goto BuildSprites_P1_NextObj;
	SETW(d2, W(d2) + spriteScreenPositionY2P(0) - spriteScreenPositionY(0)); /* Rebase from 1p to 2p coordinate space */

/* loc_16A2A: */
BuildSprites_P1_DrawSprite:
	a1 = r32(a0 + mappings);
	d1 = 0;
	if (!(d4 & (1 << render_flags_static_mappings))) {
		SETB(d1, r8(a0 + mapping_frame));
		SETW(d1, W(d1) + W(d1));
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1));
		a1 += 2;
		SETW(d1, W(d1) - 1);
		if ((s16)W(d1) < 0)
			goto BuildSprites_P1_SetOnScreen;
	}
	DrawSprite_2P();

BuildSprites_P1_SetOnScreen:
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_on_screen);

/* loc_16A50: */
BuildSprites_P1_NextObj:
	SETW(d6, W(d6) + 2);
	count -= 2;
	if (count != 0)
		goto BuildSprites_P1_ObjLoop;

/* loc_16A5A: */
BuildSprites_P1_NextLevel:
	a4 += object_display_list_size;
	if (dbf(&d7))
		goto BuildSprites_P1_LevelLoop;
	w8(Sprite_count, B(d5));
	/* Terminate the sprite list.
	 * If the sprite list is full, then set the link field of the last
	 * entry to 0. Otherwise, push the next sprite offscreen and set its
	 * link field to 0. You might be thinking why this doesn't just do the
	 * first one no matter what. Well, think about what if the sprite list
	 * was empty: then it would access data before the start of the list. */
	if (B(d5) < 80)
		w32(a2, 0);
	else
		w8(a2 - 5, 0);

	/* build sprites for player 2 */
	BuildSprites_P2();
}

/* loc_16A7A: */
static void BuildSprites_P2(void)
{
	u16 count;

	if (fix.sprite_table_page_flip) {
		/* Modify the back buffer. */
		a2 = Sprite_Table_P2;
		if (r8(Current_sprite_table_page) != 0)
			a2 = Sprite_Table_P2_Alternate;
	} else {
		/* tst.w (Hint_flag).w / bne.s BuildSprites_P2
		 * has H-int occured yet? if not, wait
		 *
		 * The horizontal interrupt uploads the previous Sprite_Table_P2 to
		 * the VDP, so the original must not start overwriting the table
		 * before it. Here the interrupt only runs when the frame is drawn,
		 * so this takes what it would upload now (see WaitForHInt). */
		WaitForHInt();
		a2 = Sprite_Table_P2;
	}
	d5 = 0;
	d4 = 0;
	if (r8(Level_started_flag) != 0) {
		BuildHUD_P2();
		BuildRings_P2();
	}
	a4 = Object_Display_Lists;
	d7 = total_object_display_lists - 1;

/* loc_16A9C: */
BuildSprites_P2_LevelLoop:
	SETW(d0, r16(a4));
	if (W(d0) == 0)
		goto BuildSprites_P2_NextLevel;
	count = W(d0);
	d6 = 2;

/* loc_16AA6: */
BuildSprites_P2_ObjLoop:
	a0 = EXT16(r16(a4 + EXT16(W(d6)))); /* a0=object */

	/* These is a sanity check, to detect invalid objects which should not
	 * have been queued for display. S3K gets rid of this, since it
	 * should not be needed and it just slows this code down. */
	if (r8(a0 + id) == 0)
		goto BuildSprites_P2_NextObj;

	SETB(d0, r8(a0 + render_flags));
	SETB(d4, B(d0));
	if (d0 & (1 << render_flags_multi_sprite)) {
		BuildSprites_P2_MultiDraw();
		goto BuildSprites_P2_NextObj;
	}
	SETW(d0, W(d0) & (1 << render_flags_level_fg | 1 << render_flags_level_bg));
	if (W(d0) == 0)
		goto BuildSprites_P2_ScreenSpaceObj;
	a1 = Camera_X_pos_P2;
	d0 = 0;
	SETB(d0, r8(a0 + width_pixels));
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) - r16(a1));
	SETW(d1, W(d3));
	SETW(d1, W(d1) + W(d0));
	if ((s16)W(d1) < 0)
		goto BuildSprites_P2_NextObj;
	SETW(d1, W(d3));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_width)
		goto BuildSprites_P2_NextObj;
	SETW(d3, W(d3) + spriteScreenPositionX(0));
	if (!(d4 & (1 << render_flags_explicit_height)))
		goto BuildSprites_P2_ApproxYCheck;
	d0 = 0;
	SETB(d0, r8(a0 + y_radius));
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - r16(a1 + 4));
	SETW(d1, W(d2));
	SETW(d1, W(d1) + W(d0));
	if ((s16)W(d1) < 0)
		goto BuildSprites_P2_NextObj;
	SETW(d1, W(d2));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_height)
		goto BuildSprites_P2_NextObj;
	SETW(d2, W(d2) + spriteScreenPositionY2P(screen_height));
	goto BuildSprites_P2_DrawSprite;

/* loc_16B14: */
BuildSprites_P2_ScreenSpaceObj:
	SETW(d2, r16(a0 + y_pixel));
	SETW(d3, r16(a0 + x_pixel));
	SETW(d2, W(d2) + spriteScreenPositionY2P(screen_height) - spriteScreenPositionY(0)); /* Rebase from 1p to 2p coordinate space */
	goto BuildSprites_P2_DrawSprite;

/* loc_16B22: */
BuildSprites_P2_ApproxYCheck:
	SETW(d2, r16(a0 + y_pos));
	SETW(d2, W(d2) - r16(a1 + 4));
	SETW(d2, W(d2) + spriteScreenPositionY(0));
	if (W(d2) < spriteScreenPositionY(0 - 32))
		goto BuildSprites_P2_NextObj;
	if (W(d2) >= spriteScreenPositionY(screen_height + 32))
		goto BuildSprites_P2_NextObj;
	SETW(d2, W(d2) + spriteScreenPositionY2P(screen_height) - spriteScreenPositionY(0)); /* Rebase from 1p to 2p coordinate space */

/* loc_16B3E: */
BuildSprites_P2_DrawSprite:
	a1 = r32(a0 + mappings);
	d1 = 0;
	if (!(d4 & (1 << render_flags_static_mappings))) {
		SETB(d1, r8(a0 + mapping_frame));
		SETW(d1, W(d1) + W(d1));
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1));
		a1 += 2;
		SETW(d1, W(d1) - 1);
		if ((s16)W(d1) < 0)
			goto BuildSprites_P2_SetOnScreen;
	}
	DrawSprite_2P();

BuildSprites_P2_SetOnScreen:
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_on_screen);

/* loc_16B64: */
BuildSprites_P2_NextObj:
	SETW(d6, W(d6) + 2);
	count -= 2;
	if (count != 0)
		goto BuildSprites_P2_ObjLoop;
	if (r8(Teleport_flag) != 0)
		goto BuildSprites_P2_NextLevel;
	w16(a4, 0);

/* loc_16B78: */
BuildSprites_P2_NextLevel:
	a4 += object_display_list_size;
	if (dbf(&d7))
		goto BuildSprites_P2_LevelLoop;

	if (fix.sprite_table_page_flip) {
		/* The new sprite tables are complete: signal a page flip to
		 * allow them to be uploaded to the VDP! */
		w8(Sprite_table_page_flip_pending, 0xFF);
	}

	w8(Sprite_count, B(d5));
	/* Terminate the sprite list (see above). */
	if (B(d5) != 80) {
		w32(a2, 0);
		return;
	}
	w8(a2 - 5, 0);
}

/* The two multi-sprite routines differ only in the camera and the Y base. */
static void BuildSprites_2P_MultiDraw(u32 camera, u16 y_base)
{
	u32 saved_a4 = a4;
	a4 = camera;
	a3 = EXT16(r16(a0 + art_tile));
	a5 = r32(a0 + mappings);
	d0 = 0;
	SETB(d0, r8(a0 + mainspr_width));
	SETW(d3, r16(a0 + x_pos));
	SETW(d3, W(d3) - r16(a4));
	SETW(d1, W(d3));
	SETW(d1, W(d1) + W(d0));
	if ((s16)W(d1) < 0)
		goto NextObj;
	SETW(d1, W(d3));
	SETW(d1, W(d1) - W(d0));
	if ((s16)W(d1) >= screen_width)
		goto NextObj;
	SETW(d3, W(d3) + spriteScreenPositionX(0));
	if (d4 & (1 << 4)) {
		d0 = 0;
		SETB(d0, r8(a0 + mainspr_height));
		SETW(d2, r16(a0 + y_pos));
		SETW(d2, W(d2) - r16(a4 + 4));
		SETW(d1, W(d2));
		SETW(d1, W(d1) + W(d0));
		if ((s16)W(d1) < 0)
			goto NextObj;
		SETW(d1, W(d2));
		SETW(d1, W(d1) - W(d0));
		if ((s16)W(d1) >= screen_height)
			goto NextObj;
		SETW(d2, W(d2) + y_base);
	} else {
		SETW(d2, r16(a0 + y_pos));
		SETW(d2, W(d2) - r16(a4 + 4));
		SETW(d2, W(d2) + spriteScreenPositionY(0));
		if (W(d2) < spriteScreenPositionY(0 - 32))
			goto NextObj;
		if (W(d2) >= spriteScreenPositionY(screen_height + 32))
			goto NextObj;
		SETW(d2, W(d2) + y_base - spriteScreenPositionY(0)); /* Rebase from 1p to 2p coordinate space */
	}

	d1 = 0;
	SETB(d1, r8(a0 + mainspr_mapframe));
	if (B(d1) != 0) {
		SETW(d1, W(d1) + W(d1));
		a1 = a5;
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1));
		a1 += 2;
		SETW(d1, W(d1) - 1);
		if ((s16)W(d1) >= 0) {
			u16 saved_d4 = W(d4);
			ChkDrawSprite_2P();
			SETW(d4, saved_d4);
		}
	}
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_on_screen);
	a6 = a0 + subspr_data;
	d0 = 0;
	SETB(d0, r8(a0 + mainspr_childsprites));
	{
		bool none = W(d0) == 0;
		SETW(d0, W(d0) - 1);
		if (none)
			goto NextObj;
	}

	do {
		d0 = d0 << 16 | d0 >> 16;
		SETW(d3, r16(a6));
		a6 += 2;
		SETW(d3, W(d3) - r16(a4));
		SETW(d3, W(d3) + spriteScreenPositionX(0));
		SETW(d2, r16(a6));
		a6 += 2;
		SETW(d2, W(d2) - r16(a4 + 4));
		SETW(d2, W(d2) + y_base);
		a6 += 1;
		d1 = 0;
		SETB(d1, r8(a6));
		a6 += 1;
		SETW(d1, W(d1) + W(d1));
		a1 = a5;
		a1 += EXT16(r16(a1 + EXT16(W(d1))));
		SETW(d1, r16(a1));
		a1 += 2;
		SETW(d1, W(d1) - 1);
		if ((s16)W(d1) >= 0) {
			u16 saved_d4 = W(d4);
			ChkDrawSprite_2P();
			SETW(d4, saved_d4);
		}
		d0 = d0 << 16 | d0 >> 16;
	} while (dbf(&d0));

/* loc_16C7E: BuildSprites_P1_MultiDraw_NextObj: / loc_16D68: BuildSprites_P2_MultiDraw_NextObj: */
NextObj:
	a4 = saved_a4;
}

/* loc_16B9A: */
static void BuildSprites_P1_MultiDraw(void)
{
	BuildSprites_2P_MultiDraw(Camera_X_pos, spriteScreenPositionY2P(0));
}

/* loc_16C84: */
static void BuildSprites_P2_MultiDraw(void)
{
	BuildSprites_2P_MultiDraw(Camera_X_pos_P2, spriteScreenPositionY2P(screen_height));
}

/* sub_16DA6: */
static void ChkDrawSprite_2P(void)
{
	if (!fix.sprite_table_overflow && B(d5) >= 80)
		return;
	if (fix.multisprite_2p_flip) {
		DrawSprite_2P_Cont();
		return;
	}
	/* This branch skips the X-flip and Y-flip checks, causing
	 * multi-sprite objects to not properly mirror in two player mode.
	 * An easy place to see this is Mystic Case Zone: the Crawltons
	 * badnik's body segments will always face in one direction, and only
	 * the head will be properly flipped. */
	DrawSprite_2P_Loop();
}

/* copy sprite art to VRAM, in 2-player mode
 * sub_16DAE: */
static void DrawSprite_2P(void)
{
	a3 = EXT16(r16(a0 + art_tile));
	if (!fix.sprite_table_overflow && B(d5) >= 80)
		return;
	DrawSprite_2P_Cont();
}

/* loc_16DC6: (BuildHUD_P1 and BuildHUD_P2 also jump into this directly) */
void DrawSprite_2P_Loop(void)
{
	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;
		SETB(d4, r8(a1)); a1 += 1;
		/* cells are double the height in 2P mode, so halve the number of rows */
		w8(a2, r8(SpriteSizes_2P + EXT16(W(d4)))); a2 += 1;
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		w16(a2, W(d0)); a2 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);
		w16(a2, W(d0)); a2 += 2;
	} while (dbf(&d1));
	/* return_16DF2: DrawSprite_2P_Done: */
}

static void DrawSprite_2P_Cont(void)
{
	if (d4 & 1)
		goto DrawSprite_2P_FlipX;
	if (d4 & 2)
		goto DrawSprite_2P_FlipY;
	DrawSprite_2P_Loop();
	return;

/* loc_16E04: */
DrawSprite_2P_FlipX:
	if (d4 & 2)
		goto DrawSprite_2P_FlipXY;

	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETW(d0, EXT8(B(d0)));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;
		SETB(d4, r8(a1)); a1 += 1;
		w8(a2, r8(SpriteSizes_2P + EXT16(W(d4)))); a2 += 1;
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		SETW(d0, W(d0) ^ 0x800);
		w16(a2, W(d0)); a2 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, -W(d0));
		SETB(d4, r8(byte_16E46 + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);
		w16(a2, W(d0)); a2 += 2;
	} while (dbf(&d1));
	return;

/* loc_16E66: */
DrawSprite_2P_FlipY:
	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETB(d4, r8(a1));
		SETW(d0, EXT8(B(d0)));
		SETW(d0, -W(d0));
		SETB(d4, r8(byte_16E56 + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;
		SETB(d4, r8(a1)); a1 += 1;
		w8(a2, r8(SpriteSizes_2P_2 + EXT16(W(d4)))); a2 += 1;
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		SETW(d0, W(d0) ^ 0x1000);
		w16(a2, W(d0)); a2 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);
		w16(a2, W(d0)); a2 += 2;
	} while (dbf(&d1));
	return;

/* loc_16EC2: */
DrawSprite_2P_FlipXY:
	do {
		if (SPRITE_LIMIT_REACHED())
			return;
		SETB(d0, r8(a1)); a1 += 1;
		SETB(d4, r8(a1));
		SETW(d0, EXT8(B(d0)));
		SETW(d0, -W(d0));
		SETB(d4, r8(byte_16EB2 + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));
		SETW(d0, W(d0) + W(d2));
		w16(a2, W(d0)); a2 += 2;
		SETB(d4, r8(a1)); a1 += 1;
		w8(a2, r8(SpriteSizes_2P_2 + EXT16(W(d4)))); a2 += 1;
		SETB(d5, B(d5) + 1);
		w8(a2, B(d5)); a2 += 1;
		a1 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, W(d0) + W(a3));
		SETW(d0, W(d0) ^ 0x1800);
		w16(a2, W(d0)); a2 += 2;
		SETW(d0, r16(a1)); a1 += 2;
		SETW(d0, -W(d0));
		SETB(d4, r8(byte_16F06 + EXT16(W(d4))));
		SETW(d0, W(d0) - W(d4));
		SETW(d0, W(d0) + W(d3));
		SETW(d0, W(d0) & 0x1FF);
		if (W(d0) == 0)
			SETW(d0, W(d0) + 1);
		w16(a2, W(d0)); a2 += 2;
	} while (dbf(&d1));
}

/* Unused leftover code from Sonic 1: checks whether an object is off-screen
 * loc_16F16: (returns d0 = 0 when visible, 1 when not) */
void ChkObjectVisible(void)
{
	SETW(d0, r16(a0 + x_pos)); /* a0=object */
	SETW(d0, W(d0) - r16(Camera_X_pos));
	if ((s16)W(d0) < 0)
		goto offscreen;
	if ((s16)W(d0) >= screen_width)
		goto offscreen;
	SETW(d1, r16(a0 + y_pos));
	SETW(d1, W(d1) - r16(Camera_Y_pos));
	if ((s16)W(d1) < 0)
		goto offscreen;
	if ((s16)W(d1) >= screen_height)
		goto offscreen;
	d0 = 0;
	return;

offscreen:
	d0 = 1;
}

/* Unused leftover code from Sonic 1: checks whether an object is off-screen
 * with more precision than the above code, taking the object's width into account
 * loc_16F3E: */
void ChkPartiallyVisible(void)
{
	d1 = 0;
	SETB(d1, r8(a0 + width_pixels)); /* a0=object */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - r16(Camera_X_pos));
	SETW(d0, W(d0) + W(d1));
	if ((s16)W(d0) < 0)
		goto offscreen;
	SETW(d1, W(d1) + W(d1));
	SETW(d0, W(d0) - W(d1));
	if ((s16)W(d0) >= screen_width)
		goto offscreen;
	SETW(d1, r16(a0 + y_pos));
	SETW(d1, W(d1) - r16(Camera_Y_pos));
	if ((s16)W(d1) < 0)
		goto offscreen;
	if ((s16)W(d1) >= screen_height)
		goto offscreen;
	d0 = 0;
	return;

offscreen:
	d0 = 1;
}
