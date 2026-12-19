/*
 * Palette fading and loading. s2.asm: Pal_FadeToBlack, PalLoad_*.
 * (The other fades are translated with the screens that use them.)
 */
#include "s2.h"

static void Pal_FadeToBlack_UpdateColour(void);

/* sub_246A: Pal_FadeFrom: */
void Pal_FadeToBlack(void)
{
	w16(Palette_fade_range, 0x3F);

	SETW(d4, 0x15);

	do { /* .nextframe: */
		w8(Vint_routine, VintID_Fade);
		WaitForVint();
		Pal_FadeToBlack_UpdateAllColours();
		RunPLC_RAM();
	} while (dbf(&d4));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update all colours once
 * ---------------------------------------------------------------------------
 * sub_248A: Pal_FadeOut: */
void Pal_FadeToBlack_UpdateAllColours(void)
{
	/* Update above-water palette */
	d0 = 0;
	a0 = Normal_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour: */
		Pal_FadeToBlack_UpdateColour();
	} while (dbf(&d0));

	/* Notice how this one lacks a check for
	 * if Water_flag is set, unlike Pal_FadeFromBlack? */

	/* Update underwater palette */
	d0 = 0;
	a0 = Underwater_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour2: */
		Pal_FadeToBlack_UpdateColour();
	} while (dbf(&d0));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update a single colour once
 * ---------------------------------------------------------------------------
 * sub_24B8: Pal_DecColor: */
static void Pal_FadeToBlack_UpdateColour(void)
{
	SETW(d2, r16(a0));
	if (W(d2) == 0)
		goto updatenone;
	/* .updatered: */
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xE);
	if (W(d1) == 0)
		goto updategreen;
	w16(a0, r16(a0) - 2); /* decrease red value */
	a0 += 2;
	return;

/* loc_24C8: Pal_DecGreen: */
updategreen:
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xE0);
	if (W(d1) == 0)
		goto updateblue;
	w16(a0, r16(a0) - 0x20); /* decrease green value */
	a0 += 2;
	return;

/* loc_24D6: Pal_DecBlue: */
updateblue:
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xE00);
	if (W(d1) == 0)
		goto updatenone;
	w16(a0, r16(a0) - 0x200); /* decrease blue value */
	a0 += 2;
	return;

/* loc_24E4: Pal_DecNone: */
updatenone:
	a0 += 2;
}

static void Pal_FadeFromBlack_UpdateAllColours(void);

/* ---------------------------------------------------------------------------
 * Subroutine to fade in from black
 * ---------------------------------------------------------------------------
 * sub_23C6: Pal_FadeTo: */
void Pal_FadeFromBlack(void)
{
	w16(Palette_fade_range, 0x3F);
	d0 = 0;
	a0 = Normal_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));
	d1 = 0;
	SETB(d0, r8(Palette_fade_length));
	/* loc_23DE: Pal_ToBlack: */
	do { /* .palettewrite: */
		w16(a0, W(d1));
		a0 += 2;
	} while (dbf(&d0)); /* fill palette with $000 (black) */

	SETW(d4, 0x15);

	do { /* .nextframe: */
		w8(Vint_routine, VintID_Fade);
		WaitForVint();
		Pal_FadeFromBlack_UpdateAllColours();
		RunPLC_RAM();
	} while (dbf(&d4));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update all colours once
 * ---------------------------------------------------------------------------
 * sub_23FE: Pal_FadeIn: */
static void Pal_FadeFromBlack_UpdateAllColours(void)
{
	/* Update above-water palette */
	d0 = 0;
	a0 = Normal_palette;
	a1 = Target_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));
	a1 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour: */
		Pal_FadeFromBlack_UpdateColour();
	} while (dbf(&d0));

	if (r8(Water_flag) == 0)
		return;
	/* Update underwater palette */
	d0 = 0;
	a0 = Underwater_palette;
	a1 = Underwater_target_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));
	a1 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour2: */
		Pal_FadeFromBlack_UpdateColour();
	} while (dbf(&d0));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update a single colour once
 * ---------------------------------------------------------------------------
 * sub_243E: Pal_AddColor: */
void Pal_FadeFromBlack_UpdateColour(void)
{
	SETW(d2, r16(a1));
	a1 += 2;
	SETW(d3, r16(a0));
	if (W(d3) == W(d2))
		goto updatenone;

	/* .updateblue: */
	SETW(d1, W(d3));
	SETW(d1, W(d1) + 0x200); /* increase blue value */
	if (W(d1) > W(d2))       /* has blue reached threshold level? */
		goto updategreen;    /* if yes, branch */
	w16(a0, W(d1));          /* update palette */
	a0 += 2;
	return;

/* loc_2454: Pal_AddGreen: */
updategreen:
	SETW(d1, W(d3));
	SETW(d1, W(d1) + 0x20); /* increase green value */
	if (W(d1) > W(d2))
		goto updatered;
	w16(a0, W(d1)); /* update palette */
	a0 += 2;
	return;

/* loc_2462: Pal_AddRed: */
updatered:
	w16(a0, r16(a0) + 2); /* increase red value */
	a0 += 2;
	return;

/* loc_2466: Pal_AddNone: */
updatenone:
	a0 += 2;
}

/* Shared body of the four PalLoad routines: copy the palette that a1 points
 * at (inside PalPointers) to its place in RAM, moved by `delta` bytes. */
static void PalLoad(u32 delta)
{
	a2 = r32(a1);
	a1 += 4;
	a3 = EXT16(r16(a1));
	a1 += 2;
	a3 += delta;

	SETW(d7, r16(a1));
	a1 += 2;
	do {
		w32(a3, r32(a2));
		a2 += 4; a3 += 4;
	} while (dbf(&d7));
}

/* sub_2712: PalLoad1: */
void PalLoad_ForFade(void)
{
	a1 = PalPointers;
	SETW(d0, W(d0) << 3);
	a1 += EXT16(W(d0));
	PalLoad(Target_palette - Normal_palette);
}

/* sub_272E: PalLoad2: */
void PalLoad_Now(void)
{
	a1 = PalPointers;
	SETW(d0, W(d0) << 3);
	a1 += EXT16(W(d0));
	PalLoad(0);
}

/* sub_2746: PalLoad3_Water: */
void PalLoad_Water_Now(void)
{
	a1 = PalPointers;
	SETW(d0, W(d0) << 3);
	a1 += EXT16(W(d0));
	PalLoad(0u - (Normal_palette - Underwater_palette));
}

/* sub_2764: PalLoad4_Water: */
void PalLoad_Water_ForFade(void)
{
	a1 = PalPointers;
	SETW(d0, W(d0) << 3);
	a1 += EXT16(W(d0));
	PalLoad(0u - (Normal_palette - Underwater_target_palette));
}

static void Pal_FadeFromWhite_UpdateAllColours(void);
static void Pal_FadeFromWhite_UpdateColour(void);
static void Pal_FadeToWhite_UpdateAllColours(void);
void Pal_FadeToWhite_UpdateColour(void);

/* ---------------------------------------------------------------------------
 * Subroutine to fade in from white (used when you leave a special stage)
 * ---------------------------------------------------------------------------
 * sub_24BC: Pal_MakeWhite: */
void Pal_FadeFromWhite(void)
{
	w16(Palette_fade_range, 0x3F);
	d0 = 0;
	a0 = Normal_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));
	SETW(d1, 0xEEE);

	SETB(d0, r8(Palette_fade_length));
	do { /* .palettewrite: */
		w16(a0, W(d1));
		a0 += 2;
	} while (dbf(&d0));

	SETW(d4, 0x15);

	do { /* .nextframe: */
		w8(Vint_routine, VintID_Fade);
		WaitForVint();
		Pal_FadeFromWhite_UpdateAllColours();
		RunPLC_RAM();
	} while (dbf(&d4));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update all colours once
 * ---------------------------------------------------------------------------
 * sub_2522: Pal_WhiteToBlack: */
static void Pal_FadeFromWhite_UpdateAllColours(void)
{
	/* Update above-water palette */
	d0 = 0;
	a0 = Normal_palette;
	a1 = Target_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));
	a1 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour: */
		Pal_FadeFromWhite_UpdateColour();
	} while (dbf(&d0));

	if (r8(Water_flag) == 0)
		return;
	/* Update underwater palette */
	d0 = 0;
	a0 = Underwater_palette;
	a1 = Underwater_target_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));
	a1 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour2: */
		Pal_FadeFromWhite_UpdateColour();
	} while (dbf(&d0));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update a single colour once
 * ---------------------------------------------------------------------------
 * sub_2562: Pal_DecColor2: */
static void Pal_FadeFromWhite_UpdateColour(void)
{
	SETW(d2, r16(a1));
	a1 += 2;
	SETW(d3, r16(a0));
	if (W(d3) == W(d2))
		goto updatenone;
	/* .updateblue: */
	SETW(d1, W(d3));
	{
		bool carry = W(d1) < 0x200;
		SETW(d1, W(d1) - 0x200); /* decrease blue value */
		if (carry)
			goto updategreen;
	}
	if (W(d1) < W(d2))
		goto updategreen;
	w16(a0, W(d1));
	a0 += 2;
	return;

/* loc_257A: Pal_DecGreen2: */
updategreen:
	SETW(d1, W(d3));
	{
		bool carry = W(d1) < 0x20;
		SETW(d1, W(d1) - 0x20); /* decrease green value */
		if (carry)
			goto updatered;
	}
	if (W(d1) < W(d2))
		goto updatered;
	w16(a0, W(d1));
	a0 += 2;
	return;

/* loc_258A: Pal_DecRed2: */
updatered:
	w16(a0, r16(a0) - 2); /* decrease red value */
	a0 += 2;
	return;

/* loc_258E: Pal_DecNone2: */
updatenone:
	a0 += 2;
}

/* ---------------------------------------------------------------------------
 * Subroutine to fade out to white (used when you enter a special stage)
 * ---------------------------------------------------------------------------
 * sub_2592: Pal_MakeFlash: */
void Pal_FadeToWhite(void)
{
	w16(Palette_fade_range, 0x3F);

	SETW(d4, 0x15);

	do { /* .nextframe: */
		w8(Vint_routine, VintID_Fade);
		WaitForVint();
		Pal_FadeToWhite_UpdateAllColours();
		RunPLC_RAM();
	} while (dbf(&d4));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update all colours once
 * ---------------------------------------------------------------------------
 * sub_25B2: Pal_ToWhite: */
static void Pal_FadeToWhite_UpdateAllColours(void)
{
	/* Update above-water palette */
	d0 = 0;
	a0 = Normal_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour: */
		Pal_FadeToWhite_UpdateColour();
	} while (dbf(&d0));

	/* Notice how this one lacks a check for
	 * if Water_flag is set, unlike Pal_FadeFromWhite? */

	/* Update underwater palette */
	d0 = 0;
	a0 = Underwater_palette;
	SETB(d0, r8(Palette_fade_start));
	a0 += EXT16(W(d0));

	SETB(d0, r8(Palette_fade_length));
	do { /* .nextcolour2: */
		Pal_FadeToWhite_UpdateColour();
	} while (dbf(&d0));
}

/* ---------------------------------------------------------------------------
 * Subroutine to update a single colour once
 * ---------------------------------------------------------------------------
 * sub_25E0: Pal_AddColor2: */
void Pal_FadeToWhite_UpdateColour(void)
{
	SETW(d2, r16(a0));
	if (W(d2) == 0xEEE)
		goto updatenone;
	/* .updatered: */
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xE);
	if (W(d1) == 0xE)
		goto updategreen;
	w16(a0, r16(a0) + 2); /* increase red value */
	a0 += 2;
	return;

/* loc_25F8: Pal_AddGreen2: */
updategreen:
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xE0);
	if (W(d1) == 0xE0)
		goto updateblue;
	w16(a0, r16(a0) + 0x20); /* increase green value */
	a0 += 2;
	return;

/* loc_260A: Pal_AddBlue2: */
updateblue:
	SETW(d1, W(d2));
	SETW(d1, W(d1) & 0xE00);
	if (W(d1) == 0xE00)
		goto updatenone;
	w16(a0, r16(a0) + 0x200); /* increase blue value */
	a0 += 2;
	return;

/* loc_261C: Pal_AddNone2: */
updatenone:
	a0 += 2;
}
