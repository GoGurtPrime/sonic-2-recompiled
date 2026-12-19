/*
 * Drawing the level's blocks into the VDP's planes as the camera moves.
 * s2.asm: LoadTilesAsYouMove (loc_DA5C) .. DrawInitialBG.
 *
 * Throughout: a2 = scroll flags, a3 = camera, a4 = level layout row,
 * a5/a6 = VDP control/data port, d2 = high word of the plane's VRAM write
 * command, d4/d5 = Y/X position.
 */
#include "s2.h"

static void Draw_FG(void);
static void Draw_FG_P2(void);
static void Draw_BG1(void);
static void Draw_BG2(void);
static void Draw_BG3(void);
static void DrawBlockColumn_CustomHeight(void);
static void GetAddressOfBlockInChunk(void);
static void ProcessAndWriteBlock_Horizontal(void);
static void ProcessAndWriteBlock_Vertical(void);

#define SWAP(r) ((r) = (r) << 16 | (r) >> 16)

/* bclr #bit,(address): clear the bit, and say whether it was set */
static bool bclr(u32 address, int bit)
{
	u8 value = r8(address);
	w8(address, value & ~(1 << bit));
	return (value >> bit) & 1;
}

/* ---------------------------------------------------------------------------
 * Subroutine to display correct tiles as you move
 * ---------------------------------------------------------------------------
 * loc_DA5C: */
void LoadTilesAsYouMove(void)
{
	a5 = VDP_control_port;
	a6 = VDP_data_port;
	a2 = Scroll_flags_BG_copy;
	a3 = Camera_BG_copy;
	a4 = Level_Layout + 0x80; /* first background line */
	SETW(d2, vdpComm(VRAM_Plane_B_Name_Table, VRAM, WRITE) >> 16);
	Draw_BG1();
	a2 = Scroll_flags_BG2_copy; /* referred to in CPZ deformation routine, but cleared right after */
	a3 = Camera_BG2_copy;
	Draw_BG2(); /* Essentially unused, though */
	a2 = Scroll_flags_BG3_copy;
	a3 = Camera_BG3_copy;
	Draw_BG3(); /* used in CPZ deformation routine */
	if (r16(Two_player_mode) != 0) {
		a2 = Scroll_flags_copy_P2;
		a3 = Camera_P2_copy; /* second player camera */
		a4 = Level_Layout;
		SETW(d2, vdpComm(VRAM_Plane_A_Name_Table_2P, VRAM, WRITE) >> 16);
		Draw_FG_P2();
	}
	a2 = Scroll_flags_copy;
	a3 = Camera_RAM_copy;
	a4 = Level_Layout;
	SETW(d2, vdpComm(VRAM_Plane_A_Name_Table, VRAM, WRITE) >> 16);
	if (r8(Screen_redraw_flag) == 0) {
		Draw_FG();
		return;
	}
	w8(Screen_redraw_flag, 0);
	d4 = (u32)-block_width; /* X (relative to camera) */
	d6 = (1 + screen_height / block_height + 1) - 1; /* Cover the screen, plus an extra row at the top and bottom. */

	/* loc_DACE: Draw_All: */
	do {
		/* Redraw the whole screen. */
		u32 saved_d4 = d4, saved_d5 = d5, saved_d6 = d6;
		d5 = (u32)-block_width; /* X (relative) */
		SETW(d1, W(d4));
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, W(d1));
		d5 = (u32)-block_width; /* X (relative) */
		DrawBlockRow();         /* draw the current row */
		d4 = saved_d4; d5 = saved_d5; d6 = saved_d6;
		SETW(d4, W(d4) + block_height); /* move onto the next row */
	} while (dbf(&d6)); /* repeat for all rows */
	w8(Scroll_flags_copy, 0);
}

/* loc_DAF6: */
static void Draw_FG(void)
{
	if (r8(a2) == 0) /* is any scroll flag set? */
		return;      /* if not, branch */
	if (bclr(a2, scroll_flag_fg_up)) { /* has the level scrolled up? */
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		DrawBlockRow(); /* redraw upper row */
	}
	if (bclr(a2, scroll_flag_fg_down)) { /* has the level scrolled down? */
		SETW(d4, screen_height);
		d5 = (u32)-block_width;
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, screen_height);
		d5 = (u32)-block_width;
		DrawBlockRow(); /* redraw bottom row */
	}
	if (bclr(a2, scroll_flag_fg_left)) { /* has the level scrolled to the left? */
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		DrawBlockColumn(); /* redraw left-most column */
	}
	if (bclr(a2, scroll_flag_fg_right)) { /* has the level scrolled to the right? */
		d4 = (u32)-block_height;
		SETW(d5, screen_width);
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = (u32)-block_height;
		SETW(d5, screen_width);
		DrawBlockColumn(); /* redraw right-most column */
	}
}

/* sub_DB5C: */
static void Draw_FG_P2(void)
{
	if (r8(a2) == 0)
		return;
	if (bclr(a2, scroll_flag_fg_up)) {
		d4 = (u32)-block_height; /* Y offset */
		d5 = (u32)-block_width;  /* X offset */
		CalculateVRAMAddressOfBlockForPlayer2();
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		DrawBlockRow();
	}
	if (bclr(a2, scroll_flag_fg_down)) {
		SETW(d4, screen_height);
		d5 = (u32)-block_width;
		CalculateVRAMAddressOfBlockForPlayer2();
		SETW(d4, screen_height);
		d5 = (u32)-block_width;
		DrawBlockRow();
	}
	if (bclr(a2, scroll_flag_fg_left)) {
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		CalculateVRAMAddressOfBlockForPlayer2();
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		DrawBlockColumn();
	}
	if (bclr(a2, scroll_flag_fg_right)) {
		d4 = (u32)-block_height;
		SETW(d5, screen_width);
		CalculateVRAMAddressOfBlockForPlayer2();
		d4 = (u32)-block_height;
		SETW(d5, screen_width);
		DrawBlockColumn();
	}
}

/* sub_DBC2: */
static void Draw_BG1(void)
{
	if (r8(a2) == 0)
		return;
	if (bclr(a2, scroll_flag_bg1_up)) {
		d4 = (u32)-block_height; /* Y offset */
		d5 = (u32)-block_width;  /* X offset */
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		DrawBlockRow();
	}
	if (bclr(a2, scroll_flag_bg1_down)) {
		SETW(d4, screen_height);
		d5 = (u32)-block_width;
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, screen_height);
		d5 = (u32)-block_width;
		DrawBlockRow();
	}
	if (bclr(a2, scroll_flag_bg1_left)) {
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		DrawBlockColumn();
	}
	if (bclr(a2, scroll_flag_bg1_right)) {
		d4 = (u32)-block_height;
		SETW(d5, screen_width);
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = (u32)-block_height;
		SETW(d5, screen_width);
		DrawBlockColumn();
	}
	if (bclr(a2, scroll_flag_bg1_up_whole_row)) {
		d4 = (u32)-block_height; /* Y offset */
		d5 = 0;                  /* X (absolute) */
		CalculateVRAMAddressOfBlockForPlayer1_AbsoluteX();
		d4 = (u32)-block_height;
		d5 = 0;
		d6 = gameplay_plane_width / block_width - 1; /* The entire width of the plane in blocks minus 1. */
		DrawBlockRow_AbsoluteXCustomWidth();
	}
	if (bclr(a2, scroll_flag_bg1_down_whole_row)) {
		SETW(d4, screen_height); /* Y offset */
		d5 = 0;                  /* X (absolute) */
		CalculateVRAMAddressOfBlockForPlayer1_AbsoluteX();
		SETW(d4, screen_height);
		d5 = 0;
		d6 = gameplay_plane_width / block_width - 1; /* The entire width of the plane in blocks minus 1. */
		DrawBlockRow_AbsoluteXCustomWidth();
	}
	/* This should be no different than 'scroll_flag_bg1_up_whole_row'.
	 * The only difference between the two is that this has a relative X
	 * coordinate, but that doesn't matter since the entire row is copied
	 * anyway. */
	if (bclr(a2, scroll_flag_bg1_up_whole_row_2)) {
		d4 = (u32)-block_height; /* Y offset (relative to camera) */
		d5 = (u32)-block_width;  /* X offset (relative to camera) */
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = (u32)-block_height;
		d5 = (u32)-block_width;
		d6 = gameplay_plane_width / block_width - 1; /* The entire width of the plane in blocks minus 1. */
		DrawBlockRow_CustomWidth();
	}
	/* This should be no different than 'scroll_flag_bg1_down_whole_row'.
	 * The only difference between the two is that this has a relative X
	 * coordinate, but that doesn't matter since the entire row is copied
	 * anyway. */
	if (bclr(a2, scroll_flag_bg1_down_whole_row_2)) {
		SETW(d4, screen_height); /* Y offset (relative to camera) */
		d5 = (u32)-block_width;  /* X offset (relative to camera) */
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, screen_height);
		d5 = (u32)-block_width;
		d6 = gameplay_plane_width / block_width - 1; /* The entire width of the plane in blocks minus 1. */
		DrawBlockRow_CustomWidth();
	}
}

/* sub_DC92: */
static void Draw_BG2(void)
{
	if (r8(a2) == 0)
		return;
	/* Leftover from Sonic 1: was used by Green Hill Zone and Spring Yard Zone. */
	if (bclr(a2, scroll_flag_bg2_left)) {
		SETW(d4, block_height * 7); /* Y offset */
		d5 = (u32)-block_width;     /* X offset */
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, block_height * 7);
		d5 = (u32)-block_width;
		d6 = 3 - 1; /* Only three blocks, which works out to 48 pixels in height. */
		DrawBlockColumn_CustomHeight();
	}
	if (bclr(a2, scroll_flag_bg2_right)) {
		SETW(d4, block_height * 7); /* Y offset */
		SETW(d5, screen_width);     /* X offset */
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, block_height * 7);
		SETW(d5, screen_width);
		d6 = 3 - 1; /* Only three blocks, which works out to 48 pixels in height. */
		DrawBlockColumn_CustomHeight();
	}
}

/* (The Scrap Brain Zone drawing code that follows in the original is an
 * unused leftover from Sonic 1 and is not translated.) */

/* sub_DD82: */
static void Draw_BG3(void)
{
	if (r8(a2) == 0)
		return;
	if (r8(Current_Zone) == chemical_plant_zone) {
		Draw_BG3_CPZ();
		return;
	}
	/* (The disassembly's fixBugs build adds an Oil Ocean Zone variant here,
	 * Draw_BG3_OOZ. It needs a table that is not in the ROM and goes with a
	 * fix in SwScrl_OOZ, so it is not offered.) */

	/* Leftover from Sonic 1: was used by Green Hill Zone. */
	if (bclr(a2, scroll_flag_bg3_left)) {
		SETW(d4, block_height * 4); /* Y offset (relative to camera) */
		d5 = (u32)-block_width;     /* X offset (relative to camera) */
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, block_height * 4);
		d5 = (u32)-block_width;
		d6 = 3 - 1;
		DrawBlockColumn_CustomHeight();
	}
	if (bclr(a2, scroll_flag_bg3_right)) {
		SETW(d4, block_height * 4); /* Y offset (relative to camera) */
		SETW(d5, screen_width);     /* X offset (relative to camera) */
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, block_height * 4);
		SETW(d5, screen_width);
		d6 = 3 - 1;
		DrawBlockColumn_CustomHeight();
	}
}

/* FIX: cpz_bg_camera_section_mask - Chemical Plant's background column drawing reads past the end of its camera table */

/* loc_DE12: */
void Draw_BG3_CPZ(void)
{
	/* This is a lighty-modified duplicate of Scrap Brain Zone's drawing
	 * code (which is still in this game - it's labelled 'Draw_BG2_SBZ').
	 * This is an advanced form of the usual background-drawing code that
	 * allows each row of blocks to update and scroll independently...
	 * kind of. There are only three possible 'cameras' that each row can
	 * align itself with. Still, each row is free to decide which camera
	 * it aligns with.
	 * This could have really benefitted Oil Ocean Zone's background,
	 * which has a section that goes unseen because the regular background
	 * drawer is too primitive to display it without making the sun and
	 * clouds disappear. Using this would have avoided that.
	 * This code differs from the Scrap Brain Zone version by being
	 * hardcoded to a different table ('CPZ_CameraSections' instead of
	 * 'SBZ_CameraSections'), and lacking support for redrawing the whole
	 * row when it uses "camera 0". */

	/* Handle loading the rows as the camera moves up and down. */
	d4 = (u32)-block_height; /* Y offset */
	if (bclr(a2, scroll_flag_advanced_bg_up))
		goto doUpOrDown;
	if (!bclr(a2, scroll_flag_advanced_bg_down))
		goto checkIfShouldDoLeftOrRight;
	SETW(d4, screen_height); /* Y offset */

doUpOrDown:
	/* Select the correct camera, so that the X value of the loaded row is
	 * right. */
	a0 = CPZ_CameraSections + 1;
	SETW(d0, r16(Camera_BG_Y_pos));
	SETW(d0, W(d0) + W(d4));
	SETW(d0, W(d0) & 0x3F0); /* After right-shifting, the is a mask of $3F. Since CPZ_CameraSections is $40 items long, this is correct. */
	SETW(d0, W(d0) >> 4);
	SETB(d0, r8(a0 + EXT16(W(d0))));
	a3 = EXT16(r16(BGCameraLookup + EXT16(W(d0)))); /* Camera, either BG, BG2 or BG3 depending on Y */
	d5 = (u32)-block_width; /* X offset */
	{
		u32 saved_d4 = d4, saved_d5 = d5;
		CalculateVRAMAddressOfBlockForPlayer1();
		d4 = saved_d4; d5 = saved_d5;
	}
	DrawBlockRow();

checkIfShouldDoLeftOrRight:
	/* If there are other scroll flags set, then go do them. */
	if (r8(a2) == 0)
		return;

/* .doLeftOrRight: */
	d4 = (u32)-block_height; /* Y offset */

	/* Load left column. */
	d5 = (u32)-block_width; /* X offset */
	SETB(d0, r8(a2));
	SETB(d0, B(d0) & ((1 << scroll_flag_advanced_bg1_right) | (1 << scroll_flag_advanced_bg2_right) | (1 << scroll_flag_advanced_bg3_right)));
	if (B(d0) != 0) {
		SETB(d0, B(d0) >> 1); /* Make the left and right flags share the same bits, to simplify a calculation later. */
		w8(a2, B(d0));
		/* Load right column. */
		SETW(d5, screen_width); /* X offset */
	}
	/* Select the correct starting background section, and then begin
	 * drawing the column. */
	a0 = CPZ_CameraSections;
	SETW(d0, r16(Camera_BG_Y_pos));
	if (fix.cpz_bg_camera_section_mask) {
		SETW(d0, W(d0) & 0x3F0); /* After right-shifting, the is a mask of $3F. Since CPZ_CameraSections is $40 items long, this is correct. */
	} else {
		/* After right-shifting, the is a mask of $7F. Since CPZ_CameraSections
		 * is $40 items long, this is incorrect, and will cause accesses to
		 * exceed the bounds of CPZ_CameraSections and read invalid data. This
		 * is most notably a problem in Marble Zone's version of this code. */
		SETW(d0, W(d0) & 0x7F0);
	}
	SETW(d0, W(d0) >> 4);
	a0 = a0 + EXT16(W(d0));
	DrawBlockColumn_Advanced();
}

/* loc_DE86: */
void DrawBlockColumn_Advanced(void)
{
	bool doubleResolution = r16(Two_player_mode) != 0;

	d6 = (1 + screen_height / block_height + 1) - 1; /* Enough blocks to cover the screen, plus one more on the top and bottom. */
	d7 = vdpCommDelta(gameplay_plane_width / tile_width * 2); /* store VDP command for line increment */

	do {
		/* If the block is not part of the row that needs updating, then skip
		 * drawing it. */
		d0 = 0;
		SETB(d0, r8(a0));
		a0 += 1;
		if (r8(a2) & (1 << (d0 & 7))) {
			/* Get the correct camera and draw this block. */
			a3 = EXT16(r16(BGCameraLookup + EXT16(W(d0)))); /* Camera, either BG, BG2 or BG3 depending on Y */
			u32 saved_d4 = d4, saved_d5 = d5, saved_a0 = a0;
			GetBlock();
			d4 = saved_d4; d5 = saved_d5;
			CalculateVRAMAddressOfBlockForPlayer1();
			if (doubleResolution)
				ProcessAndWriteBlock_DoubleResolution_Vertical();
			else
				ProcessAndWriteBlock_Vertical();
			d4 = saved_d4; d5 = saved_d5; a0 = saved_a0;
		}
		/* Move onto the next block down. */
		SETW(d4, W(d4) + block_height);
	} while (dbf(&d6));

	/* Clear the scroll flags now that we're done here. */
	w8(a2, 0);
}

/* sub_DF04: DrawBlockCol1: */
void DrawBlockColumn(void)
{
	d6 = (1 + screen_height / block_height + 1) - 1; /* Enough blocks to cover the screen, plus one more on the top and bottom. */
	DrawBlockColumn_CustomHeight();
}

/* DrawBlockCol2: */
static void DrawBlockColumn_CustomHeight(void)
{
	SETW(d5, W(d5) + r16(a3));     /* add camera X pos */
	SETW(d4, W(d4) + r16(a3 + 4)); /* add camera Y pos */
	d7 = vdpCommDelta(gameplay_plane_width / tile_width * 2); /* store VDP command for line increment */
	d1 = d0; /* copy byte-swapped VDP command for later access */
	GetAddressOfBlockInChunk();
	if (r16(Two_player_mode) != 0) {
		/* .doubleResolution: */
		do {
			SETW(d3, r16(a0));
			SETW(d3, W(d3) & 0x3FF);
			SETW(d3, W(d3) << 3);
			a1 = Block_Table;
			a1 += EXT16(W(d3));
			d0 = d1;
			ProcessAndWriteBlock_DoubleResolution_Vertical();
			a0 += chunk_width / block_width * 2;
			SETW(d1, W(d1) + gameplay_plane_width / tile_width * 2);
			SETW(d1, W(d1) & (((gameplay_plane_width / tile_width) * (gameplay_plane_height / tile_height) * 2) - 1));
			SETW(d4, W(d4) + block_height);
			SETW(d0, W(d4));
			SETW(d0, W(d0) & 0x70);
			if (W(d0) == 0)
				GetAddressOfBlockInChunk();
		} while (dbf(&d6));
		return;
	}
	do {
		SETW(d3, r16(a0)); /* get ID of the 16x16 block */
		SETW(d3, W(d3) & 0x3FF);
		SETW(d3, W(d3) << 3); /* multiply by 8, the size in bytes of a 16x16 */
		a1 = Block_Table;
		a1 += EXT16(W(d3)); /* a1 = address of the current 16x16 in the block table */
		d0 = d1;
		ProcessAndWriteBlock_Vertical();
		a0 += chunk_width / block_width * 2; /* move onto the 16x16 vertically below this one */
		SETW(d1, W(d1) + gameplay_plane_width / tile_width * 2 * 2); /* draw on alternate 8x8 lines */
		SETW(d1, W(d1) & (((gameplay_plane_width / tile_width) * (gameplay_plane_height / tile_height) * 2) - 1)); /* wrap around plane (assumed to be in 64x32 mode) */
		SETW(d4, W(d4) + block_height); /* add 16 to Y offset */
		SETW(d0, W(d4));
		SETW(d0, W(d0) & 0x70); /* have we reached a new 128x128? */
		if (W(d0) == 0)
			GetAddressOfBlockInChunk(); /* otherwise, renew the block address */
	} while (dbf(&d6)); /* repeat 16 times */
}

/* sub_DF8A: DrawTiles_Vertical: DrawBlockRow: */
void DrawBlockRow_CustomWidth(void)
{
	SETW(d5, W(d5) + r16(a3));
	SETW(d4, W(d4) + r16(a3 + 4));
	DrawBlockRow_AbsoluteXAbsoluteYCustomWidth();
}

/* sub_DF92: DrawTiles_Vertical1: DrawBlockRow1: */
void DrawBlockRow(void)
{
	d6 = (1 + screen_width / block_width + 1) - 1; /* Just enough blocks to cover the screen. */
	SETW(d5, W(d5) + r16(a3)); /* add X pos */
	DrawBlockRow_AbsoluteXCustomWidth();
}

/* loc_DF96: DrawTiles_Vertical2: DrawBlockRow2: */
void DrawBlockRow_AbsoluteXCustomWidth(void)
{
	SETW(d4, W(d4) + r16(a3 + 4)); /* add Y pos */
	DrawBlockRow_AbsoluteXAbsoluteYCustomWidth();
}

/* loc_DF9A: DrawTiles_Vertical3: DrawBlockRow3: */
void DrawBlockRow_AbsoluteXAbsoluteYCustomWidth(void)
{
	u32 saved_a2, saved_d1;
	u16 saved_d6;

	if (r16(Two_player_mode) != 0) {
		/* loc_E018: DrawBlockRow_2P: .doubleResolution: */
		d1 = d0;
		SETW(d1, W(d1) | W(d2));
		SWAP(d1);
		w32(a5, d1);
		SWAP(d1);
		if ((s8)B(d1) >= 0) {
			GetAddressOfBlockInChunk();
			do {
				SETW(d3, r16(a0));
				SETW(d3, W(d3) & 0x3FF);
				SETW(d3, W(d3) << 3);
				a1 = Block_Table;
				a1 += EXT16(W(d3));
				ProcessAndWriteBlock_DoubleResolution_Horizontal();
				a0 += 2;
				SETB(d1, B(d1) + 4);
				if ((s8)B(d1) < 0) {
					SETB(d1, B(d1) & 0x7F);
					SWAP(d1);
					w32(a5, d1);
					SWAP(d1);
				}
				SETW(d5, W(d5) + block_width);
				SETW(d0, W(d5));
				SETW(d0, W(d0) & 0x70);
				if (W(d0) == 0)
					GetAddressOfBlockInChunk();
			} while (dbf(&d6));
			return;
		}
		GetAddressOfBlockInChunk();
		do {
			SETW(d3, r16(a0));
			SETW(d3, W(d3) & 0x3FF);
			SETW(d3, W(d3) << 3);
			a1 = Block_Table;
			a1 += EXT16(W(d3));
			ProcessAndWriteBlock_DoubleResolution_Horizontal();
			a0 += 2;
			SETB(d1, B(d1) + 4);
			if ((s8)B(d1) >= 0) {
				SETB(d1, B(d1) | 0x80);
				SWAP(d1);
				w32(a5, d1);
				SWAP(d1);
			}
			SETW(d5, W(d5) + block_width);
			SETW(d0, W(d5));
			SETW(d0, W(d0) & 0x70);
			if (W(d0) == 0)
				GetAddressOfBlockInChunk();
		} while (dbf(&d6));
		return;
	}
	saved_a2 = a2;
	saved_d6 = W(d6);
	a2 = Block_cache;
	d1 = d0;
	SETW(d1, W(d1) | W(d2));
	SWAP(d1); /* make VRAM write command */
	saved_d1 = d1;
	w32(a5, d1); /* set up a VRAM write at that address */
	SWAP(d1);
	GetAddressOfBlockInChunk();
	do {
		SETW(d3, r16(a0)); /* get ID of the 16x16 block */
		SETW(d3, W(d3) & 0x3FF);
		SETW(d3, W(d3) << 3); /* multiply by 8, the size in bytes of a 16x16 */
		a1 = Block_Table;
		a1 += EXT16(W(d3)); /* a1 = address of current 16x16 in the block table */
		ProcessAndWriteBlock_Horizontal();
		a0 += 2; /* move onto next 16x16 */
		SETB(d1, B(d1) + 4); /* increment VRAM write address */
		if ((s8)B(d1) < 0) {
			SETB(d1, B(d1) & 0x7F); /* restrict to a single 8x8 line */
			SWAP(d1);
			w32(a5, d1); /* set up a VRAM write at a new address */
			SWAP(d1);
		}
		SETW(d5, W(d5) + block_width); /* add 16 to X offset */
		SETW(d0, W(d5));
		SETW(d0, W(d0) & 0x70); /* have we reached a new 128x128? */
		if (W(d0) == 0)
			GetAddressOfBlockInChunk(); /* otherwise, renew the block address */
	} while (dbf(&d6)); /* repeat 22 times */
	d1 = saved_d1;
	d1 += vdpCommDelta(gameplay_plane_width / tile_width * 2); /* move onto next line */
	a2 = Block_cache;
	w32(a5, d1); /* write to this VRAM address */
	SWAP(d1);
	SETW(d6, saved_d6);
	do {
		w32(a6, r32(a2)); /* write stored 8x8s */
		a2 += 4;
		SETB(d1, B(d1) + 4); /* increment VRAM write address */
		if ((s8)B(d1) >= 0) {
			SETB(d1, B(d1) | 0x80); /* force to bottom 8x8 line */
			SWAP(d1);
			w32(a5, d1); /* set up a VRAM write at a new address */
			SWAP(d1);
		}
	} while (dbf(&d6)); /* repeat 22 times */
	a2 = saved_a2;
}

/* sub_E09E: GetBlockAddr: */
static void GetAddressOfBlockInChunk(void)
{
	u32 saved_d4 = d4, saved_d5 = d5;
	SETW(d3, W(d4));         /* d3 = camera Y pos + offset */
	SETW(d3, W(d3) + W(d3));
	SETW(d3, W(d3) & 0xF00); /* limit to units of $100 ($100 = size of a row of FG and BG 128x128s in level layout table) */
	SETW(d5, W(d5) >> 3);    /* divide by 8 */
	SETW(d0, W(d5));
	SETW(d0, W(d0) >> 4);    /* divide by 16 (overall division of 128) */
	SETW(d0, W(d0) & 0x7F);
	SETW(d0, W(d0) + W(d3)); /* get offset of current 128x128 in the level layout table */
	d3 = 0xFFFF0000;         /* moveq #-1,d3 / clr.w d3 */
	SETB(d3, r8(a4 + EXT16(W(d0)))); /* get tile ID of the current 128x128 tile */
	SETW(d3, W(d3) << 7);    /* multiply by 128, the size in bytes of a 128x128 in RAM */
	SETW(d4, W(d4) & 0x70);  /* round down to nearest 16-pixel boundary */
	SETW(d5, W(d5) & 0xE);   /* force this to be a multiple of 16 */
	SETW(d3, W(d3) + W(d4)); /* add vertical offset of current 16x16 */
	SETW(d3, W(d3) + W(d5)); /* add horizontal offset of current 16x16 */
	a0 = d3;                 /* store address, in the metablock table, of the current 16x16 */
	d4 = saved_d4; d5 = saved_d5;
}

/* sub_E0D4: ProcessAndWriteBlock: */
static void ProcessAndWriteBlock_Horizontal(void)
{
	/* Compared to 'ProcessAndWriteBlock_Vertical', this caches the bottom
	 * two tiles far later writing. This avoids the need to constantly
	 * alternate VRAM destinations. */
	if (r8(a0) & (1 << 3)) /* is this 16x16 to be Y-flipped? */
		goto flipY;        /* if it is, branch */
	if (r8(a0) & (1 << 2)) /* is this 16x16 to be X-flipped? */
		goto flipX;        /* if it is, branch */
	w32(a6, r32(a1));      /* write top two 8x8s to VRAM */
	a1 += 4;
	w32(a2, r32(a1));      /* store bottom two 8x8s for later writing */
	a1 += 4; a2 += 4;
	return;

/* ProcessAndWriteBlock_FlipX: */
flipX:
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_x << 16) | flip_x; /* toggle X-flip flag of the 8x8s */
	SWAP(d3);                      /* swap the position of the 8x8s */
	w32(a6, d3);                   /* write top two 8x8s to VRAM */
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_x << 16) | flip_x;
	SWAP(d3);
	w32(a2, d3);                   /* store bottom two 8x8s for later writing */
	a2 += 4;
	return;

/* ProcessAndWriteBlock_FlipY: */
flipY:
	if (r8(a0) & (1 << 2)) /* is this 16x16 to be X-flipped as well? */
		goto flipXY;       /* if it is, branch */
	d0 = r32(a1);
	a1 += 4;
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_y << 16) | flip_y; /* toggle Y-flip flag of the 8x8s */
	w32(a6, d3);                   /* write bottom two 8x8s to VRAM */
	d0 ^= (flip_y << 16) | flip_y;
	w32(a2, d0);                   /* store top two 8x8s for later writing */
	a2 += 4;
	return;

/* ProcessAndWriteBlock_FlipXY: */
flipXY:
	d0 = r32(a1);
	a1 += 4;
	d3 = r32(a1);
	a1 += 4;
	d3 ^= ((flip_x | flip_y) << 16) | flip_x | flip_y; /* toggle X and Y-flip flags of the 8x8s */
	SWAP(d3);
	w32(a6, d3);                   /* write bottom two 8x8s to VRAM */
	d0 ^= ((flip_x | flip_y) << 16) | flip_x | flip_y;
	SWAP(d0);
	w32(a2, d0);                   /* store top two 8x8s for later writing */
	a2 += 4;
}

/* sub_E174: ProcessAndWriteBlock2: */
static void ProcessAndWriteBlock_Vertical(void)
{
	u32 saved_d5;

	SETW(d0, W(d0) | W(d2));
	SWAP(d0);              /* make VRAM write command */
	if (r8(a0) & (1 << 3)) /* is the 16x16 to be Y-flipped? */
		goto flipY;        /* if it is, branch */
	if (r8(a0) & (1 << 2)) /* is the 16x16 to be X-flipped? */
		goto flipX;        /* if it is, branch */
	w32(a5, d0);           /* write to this VRAM address */
	w32(a6, r32(a1));      /* write top two 8x8s */
	a1 += 4;
	d0 += d7;              /* move onto next line */
	w32(a5, d0);
	w32(a6, r32(a1));      /* write bottom two 8x8s */
	a1 += 4;
	return;

/* ProcessAndWriteBlock2_FlipX: */
flipX:
	w32(a5, d0);
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_x << 16) | flip_x; /* toggle X-flip flag of the 8x8s */
	SWAP(d3);                      /* swap the position of the 8x8s */
	w32(a6, d3);                   /* write top two 8x8s */
	d0 += d7;                      /* move onto next line */
	w32(a5, d0);
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_x << 16) | flip_x;
	SWAP(d3);
	w32(a6, d3);                   /* write bottom two 8x8s */
	return;

/* ProcessAndWriteBlock2_FlipY: */
flipY:
	if (r8(a0) & (1 << 2)) /* is the 16x16 to be X-flipped as well? */
		goto flipXY;       /* if it is, branch */
	saved_d5 = d5;
	w32(a5, d0);
	d5 = r32(a1);
	a1 += 4;
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_y << 16) | flip_y; /* toggle Y-flip flag of 8x8s */
	w32(a6, d3);                   /* write bottom two 8x8s */
	d0 += d7;                      /* move onto next line */
	w32(a5, d0);
	d5 ^= (flip_y << 16) | flip_y;
	w32(a6, d5);                   /* write top two 8x8s */
	d5 = saved_d5;
	return;

/* ProcessAndWriteBlock2_FlipXY: */
flipXY:
	saved_d5 = d5;
	w32(a5, d0);
	d5 = r32(a1);
	a1 += 4;
	d3 = r32(a1);
	a1 += 4;
	d3 ^= ((flip_x | flip_y) << 16) | flip_x | flip_y; /* toggle X and Y-flip flags of 8x8s */
	SWAP(d3);                      /* swap the position of the 8x8s */
	w32(a6, d3);                   /* write bottom two 8x8s */
	d0 += d7;
	w32(a5, d0);
	d5 ^= ((flip_x | flip_y) << 16) | flip_x | flip_y;
	SWAP(d5);
	w32(a6, d5);                   /* write top two 8x8s */
	d5 = saved_d5;
}

/* sub_E136: ProcessAndWriteBlock_2P: */
void ProcessAndWriteBlock_DoubleResolution_Horizontal(void)
{
	/* In two player mode, the VDP's Interlace Mode 2 is enabled, making
	 * tiles twice as tall (16x8 instead of 8x8). Because of this, blocks
	 * are now composed of only two tiles, arranged side by side. */
	if (r8(a0) & (1 << 3))
		goto flipY;
	if (r8(a0) & (1 << 2))
		goto flipX;
	w32(a6, r32(a1));
	a1 += 4;
	return;

/* loc_E146: */
flipX:
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_x << 16) | flip_x;
	SWAP(d3);
	w32(a6, d3);
	return;

/* loc_E154: */
flipY:
	if (r8(a0) & (1 << 2))
		goto flipXY;
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_y << 16) | flip_y;
	w32(a6, d3);
	return;

/* loc_E166: */
flipXY:
	d3 = r32(a1);
	a1 += 4;
	d3 ^= ((flip_x | flip_y) << 16) | flip_x | flip_y;
	SWAP(d3);
	w32(a6, d3);
}

/* sub_E1FA: ProcessAndWriteBlock2_2P: */
void ProcessAndWriteBlock_DoubleResolution_Vertical(void)
{
	SETW(d0, W(d0) | W(d2));
	SWAP(d0);
	if (r8(a0) & (1 << 3))
		goto flipY;
	if (r8(a0) & (1 << 2))
		goto flipX;
	w32(a5, d0);
	w32(a6, r32(a1));
	a1 += 4;
	return;

/* loc_E210: */
flipX:
	w32(a5, d0);
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_x << 16) | flip_x;
	SWAP(d3);
	w32(a6, d3);
	return;

/* loc_E220: */
flipY:
	if (r8(a0) & (1 << 2))
		goto flipXY;
	w32(a5, d0);
	d3 = r32(a1);
	a1 += 4;
	d3 ^= (flip_y << 16) | flip_y;
	w32(a6, d3);
	return;

/* loc_E234: */
flipXY:
	w32(a5, d0);
	d3 = r32(a1);
	a1 += 4;
	d3 ^= ((flip_x | flip_y) << 16) | flip_x | flip_y;
	SWAP(d3);
	w32(a6, d3);
}

/* sub_E244: GetBlockPtr: */
void GetBlock(void)
{
	SETW(d5, W(d5) + r16(a3));
	SETW(d4, W(d4) + r16(a3 + 4));
	a1 = Block_Table;
	SETW(d3, W(d4));         /* d3 = camera Y pos + offset */
	SETW(d3, W(d3) + W(d3));
	SETW(d3, W(d3) & 0xF00); /* limit to units of $100 ($100 = $80 * 2, $80 = height of a 128x128) */
	SETW(d5, W(d5) >> 3);    /* divide by 8 */
	SETW(d0, W(d5));
	SETW(d0, W(d0) >> 4);    /* divide by 16 (overall division of 128) */
	SETW(d0, W(d0) & 0x7F);
	SETW(d0, W(d0) + W(d3)); /* get offset of current 128x128 in the level layout table */
	d3 = 0xFFFF0000;         /* moveq #-1,d3 / clr.w d3 */
	SETB(d3, r8(a4 + EXT16(W(d0)))); /* get tile ID of the current 128x128 tile */
	SETW(d3, W(d3) << 7);    /* multiply by 128, the size in bytes of a 128x128 in RAM */
	SETW(d4, W(d4) & 0x70);  /* round down to nearest 16-pixel boundary */
	SETW(d5, W(d5) & 0xE);   /* force this to be a multiple of 16 */
	SETW(d3, W(d3) + W(d4)); /* add vertical offset of current 16x16 */
	SETW(d3, W(d3) + W(d5)); /* add horizontal offset of current 16x16 */
	a0 = d3;                 /* store address, in the metablock table, of the current 16x16 */
	SETW(d3, r16(a0));
	SETW(d3, W(d3) & 0x3FF);
	SETW(d3, W(d3) << 3);
	a1 += EXT16(W(d3));
}

/* sub_E286: Calc_VRAM_Pos: CalcBlockVRAMPos: */
void CalculateVRAMAddressOfBlockForPlayer1(void)
{
	SETW(d5, W(d5) + r16(a3)); /* add X pos */
	CalculateVRAMAddressOfBlockForPlayer1_AbsoluteX();
}

/* CalcBlockVRAMPos2: */
void CalculateVRAMAddressOfBlockForPlayer1_AbsoluteX(void)
{
	if (r16(Two_player_mode) != 0) {
		/* loc_E2A8: CalcBlockVRAMPos_2P: .AbsoluteX_DoubleResolution: */
		SETW(d4, W(d4) + r16(a3 + 4));
		CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY_DoubleResolution();
		return;
	}
	SETW(d4, W(d4) + r16(a3 + 4)); /* add Y pos */
	CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY();
}

/* CalcBlockVRAMPos_NoCamera: */
void CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY(void)
{
	SETW(d4, W(d4) & 0xF0);  /* round down to the nearest 16-pixel boundary */
	SETW(d5, W(d5) & 0x1F0); /* round down to the nearest 16-pixel boundary */
	SETW(d4, W(d4) << 4);    /* make it into units of $100 - the height in plane A of a 16x16 */
	SETW(d5, W(d5) >> 2);    /* make it into units of 4 - the width in plane A of a 16x16 */
	SETW(d4, W(d4) + W(d5)); /* combine the two to get final address */
	/* access a VDP address in plane name table A ($C000) or B ($E000) if d2 has bit 13 unset or set */
	d0 = vdpComm(VRAM_Plane_A_Name_Table, VRAM, WRITE) & 0xFFFF;
	SWAP(d0);
	SETW(d0, W(d4)); /* make word-swapped VDP command */
}

/* loc_E2AC: CalcBlockVRAMPos_2P_NoCamera: */
void CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY_DoubleResolution(void)
{
	SETW(d4, W(d4) & 0x1F0);
	SETW(d5, W(d5) & 0x1F0);
	SETW(d4, W(d4) << 3);
	SETW(d5, W(d5) >> 2);
	SETW(d4, W(d4) + W(d5));
	/* access a VDP address in plane name table A ($C000) or B ($E000) if d2 has bit 13 unset or set */
	d0 = vdpComm(VRAM_Plane_A_Name_Table, VRAM, WRITE) & 0xFFFF;
	SWAP(d0);
	SETW(d0, W(d4));
}

/* loc_E2C2: CalcBlockVRAMPosB: */
void CalculateVRAMAddressOfBlockForPlayer2(void)
{
	if (r16(Two_player_mode) != 0)
		goto doubleResolution;
/* .regularResolution: */
	SETW(d4, W(d4) + r16(a3 + 4));
	SETW(d5, W(d5) + r16(a3));
	SETW(d4, W(d4) & 0xF0);
	SETW(d5, W(d5) & 0x1F0);
	SETW(d4, W(d4) << 4);
	SETW(d5, W(d5) >> 2);
	SETW(d4, W(d4) + W(d5));
	/* access a VDP address in 2p plane name table A ($A000) or B ($8000) if d2 has bit 13 unset or set */
	d0 = vdpComm(VRAM_Plane_A_Name_Table_2P, VRAM, WRITE) & 0xFFFF;
	SWAP(d0);
	SETW(d0, W(d4));
	return;

/* This subroutine was in Sonic 1 unused and works by swapping the bottom portion
 * of the background's nametable with that of the window plane. This allowed for a
 * third scrolling layer (used in the Tokyo Toy Show '90 demo), at the cost of the
 * bottom of the background appearing blank.
 * Now, it is instead used to draw the second player's foreground. */
doubleResolution:
	SETW(d4, W(d4) + r16(a3 + 4));
	SETW(d5, W(d5) + r16(a3));
	SETW(d4, W(d4) & 0x1F0);
	SETW(d5, W(d5) & 0x1F0);
	SETW(d4, W(d4) << 3);
	SETW(d5, W(d5) >> 2);
	SETW(d4, W(d4) + W(d5));
	/* access a VDP address in 2p plane name table A ($A000) or B ($8000) if d2 has bit 13 unset or set */
	d0 = vdpComm(VRAM_Plane_A_Name_Table_2P, VRAM, WRITE) & 0xFFFF;
	SWAP(d0);
	SETW(d0, W(d4));
}

/* Loads the background in its initial state into VRAM (plane B). Especially
 * important for levels that never re-load the background dynamically.
 * See also: DrawLevelTitleCard (loads plane A)
 * loc_E300: */
void DrawInitialBG(void)
{
	a5 = VDP_control_port;
	a6 = VDP_data_port;
	a3 = Camera_BG_X_pos;
	a4 = Level_Layout + 0x80; /* background */
	SETW(d2, vdpComm(VRAM_Plane_B_Name_Table, VRAM, WRITE) >> 16);
	if (fix.initial_bg_cutoff) {
		/* The purpose of this function is to dynamically load a portion of
		 * the background, based on where the BG camera is pointing. This
		 * makes plenty of sense for levels that dynamically load their
		 * background to Plane B. However, not all levels do this: some are
		 * content with just loading their entire (small) background to
		 * Plane B and leaving it there, untouched.
		 * Unfortunately, that does not mesh well with this function: if the
		 * camera is too high or too low, then only part of the background
		 * will be properly loaded. This bug most visibly manifests itself in
		 * Casino Night Zone Act 1, where the background abruptly cuts off at
		 * the bottom.
		 * To work around this, an ugly hack was added, to cause the function
		 * to load a portion of the background 16 pixels lower than normal.
		 * However, this hack applies to both Act 1 AND Act 2, resulting in
		 * Act 2's background being cut off at the top.
		 * Sonic 3 & Knuckles fixed this problem for good by giving each zone
		 * its own background initialisation function (see 'LevelSetup' in the
		 * Sonic & Knuckles disassembly). This fix won't go quite that far,
		 * but it will give these 'static' backgrounds their own
		 * initialisation logic, much like two player Mystic Cave Zone does. */
		SETB(d0, r8(Current_Zone));
		if (B(d0) == emerald_hill_zone || B(d0) == casino_night_zone || B(d0) == hill_top_zone) {
			/* DrawInitialBG_LoadWholeBackground_512x256: */
			d4 = 0; /* Absolute plane Y coordinate. */
			d6 = gameplay_plane_height / block_height - 1; /* Height of plane in blocks minus 1. */
			do {
				u32 saved_d4 = d4, saved_d5 = d5, saved_d6 = d6;
				d5 = 0;
				SETW(d1, W(d4));
				if (r16(Two_player_mode) == 0)
					CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY();
				else
					CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY_DoubleResolution();
				SETW(d4, W(d1));
				d5 = 0;
				d6 = gameplay_plane_width / block_width - 1; /* Width of plane in blocks minus 1. */
				DrawBlockRow_AbsoluteXAbsoluteYCustomWidth();
				d4 = saved_d4; d5 = saved_d5; d6 = saved_d6;
				SETW(d4, W(d4) + block_height);
			} while (dbf(&d6));
			return;
		}
		d4 = (u32)-block_height;
	} else {
		/* This is a nasty hack to work around the bug described above. */
		d4 = 0;
		if (r8(Current_Zone) == casino_night_zone)
			goto drawRows;
		d4 = (u32)-block_height;
	}
	if (r16(Two_player_mode) != 0 && r8(Current_Zone) == mystic_cave_zone) {
		/* loc_E396: DrawInitialBG_LoadWholeBackground_512x512:
		 * Mystic Cave Zone loads its entire background at once in two player
		 * mode, since the plane is big enough to fit it, unlike in one player
		 * mode (512x512 instead of 512x256). */
		d4 = 0; /* Absolute plane Y coordinate. */
		d6 = gameplay_plane_height_2p / block_height - 1; /* Height of plane in blocks minus 1. */
		do {
			u32 saved_d4 = d4, saved_d5 = d5, saved_d6 = d6;
			d5 = 0;
			SETW(d1, W(d4));
			CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY_DoubleResolution();
			SETW(d4, W(d1));
			d5 = 0;
			d6 = gameplay_plane_width / block_width - 1; /* Width of plane in blocks minus 1. */
			DrawBlockRow_AbsoluteXAbsoluteYCustomWidth();
			d4 = saved_d4; d5 = saved_d5; d6 = saved_d6;
			SETW(d4, W(d4) + block_height);
		} while (dbf(&d6));
		return;
	}

drawRows:
	d6 = gameplay_plane_height / block_height - 1; /* Height of plane in blocks minus 1. */
	do {
		u32 saved_d4 = d4, saved_d5 = d5, saved_d6 = d6;
		d5 = 0;
		SETW(d1, W(d4));
		CalculateVRAMAddressOfBlockForPlayer1();
		SETW(d4, W(d1));
		d5 = 0;
		d6 = gameplay_plane_width / block_width - 1; /* Width of plane in blocks minus 1. */
		DrawBlockRow_CustomWidth();
		d4 = saved_d4; d5 = saved_d5; d6 = saved_d6;
		SETW(d4, W(d4) + block_height);
	} while (dbf(&d6));
}
