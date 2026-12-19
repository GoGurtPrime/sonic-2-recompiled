/*
 * Animated level art: tiles that are reloaded from uncompressed art to
 * animate them. s2.asm: AniArt_Load (loc_3FCC4), PLC_DYNANM, Dynamic_*,
 * PatchHTZTiles (loc_407C0).
 */
#include "s2.h"

/* loc_3FCC4: */
void AniArt_Load(void)
{
	d0 = 0;
	SETB(d0, r8(Current_Zone));
	SETW(d0, W(d0) + W(d0));
	SETW(d0, W(d0) + W(d0));
	SETW(d1, r16(PLC_DYNANM + 2 + EXT16(W(d0))));
	a2 = PLC_DYNANM + EXT16(W(d1));
	SETW(d0, r16(PLC_DYNANM + EXT16(W(d0))));

	/* ---------------------------------------------------------------------------
	 * ZONE ANIMATION PROCEDURES AND SCRIPTS
	 *
	 * Each zone gets two entries in this jump table. The first entry points to the
	 * zone's animation procedure (usually Dynamic_Normal, but some zones have special
	 * procedures for complicated animations). The second points to the zone's animation
	 * script.
	 *
	 * Note that Animated_Null is not a valid animation script, so don't pair it up
	 * with anything except Dynamic_Null, or bad things will happen (for example, a bus error exception).
	 * --------------------------------------------------------------------------- */
	switch (PLC_DYNANM + EXT16(W(d0))) {
	case ADDR_Dynamic_Null:   Dynamic_Null(); break;
	case ADDR_Dynamic_Normal: Dynamic_Normal(); break;
	case ADDR_Dynamic_HTZ:    Dynamic_HTZ(); break;
	case ADDR_Dynamic_CNZ:    Dynamic_CNZ(); break;
	case ADDR_Dynamic_ARZ:    Dynamic_ARZ(); break;
	default:                  break; /* (no such entry in PLC_DYNANM) */
	}
}

void Dynamic_Null(void)
{
}

void Dynamic_HTZ(void)
{
	u32 saved_a2;

	/* More unused two-player code... */
	if (r16(Two_player_mode) != 0) {
		Dynamic_Normal();
		return;
	}

	/* .doMountainArt:
	 * Upload dynamic mountain art. */
	a3 = Anim_Counters;
	d0 = 0;
	SETW(d1, r16(Camera_X_pos));
	SETW(d1, -W(d1));
	SETW(d1, (s16)W(d1) >> 3);
	SETW(d0, r16(Camera_X_pos));
	SETW(d0, W(d0) >> 4);
	SETW(d0, W(d0) + W(d1));
	SETW(d0, W(d0) - 0x10);
	d0 = ((d0 % 0x30) << 16) | ((d0 / 0x30) & 0xFFFF); /* divu.w #$30,d0 */
	d0 = (d0 >> 16) | (d0 << 16);                      /* swap d0 */
	if (B(d0) != r8(a3 + 1)) {
		w8(a3 + 1, B(d0));
		SETW(d2, W(d0));
		SETW(d0, W(d0) & 7);
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) + W(d0));
		SETW(d1, W(d0));
		SETW(d0, W(d0) + W(d0));
		SETW(d0, W(d0) + W(d1));
		SETW(d2, W(d2) & 0x38);
		SETW(d2, W(d2) >> 2);
		SETW(d0, W(d0) + W(d2));
		/* word_3FD9C: .offsets: HTZ mountain art main RAM addresses? */
		a4 = Dynamic_HTZ_offsets + EXT16(W(d0));
		d5 = 5;
		SETW(d4, tiles_to_bytes(ArtTile_ArtUnc_HTZMountains));
		/* loc_3FD7C: .mountainLoop: */
		do {
			d1 = 0xFFFFFFFF;
			SETW(d1, r16(a4));
			a4 += 2;
			d1 &= 0xFFFFFF;
			SETW(d2, W(d4));
			d3 = 4 * 0x10; /* tiles_to_words(4): DMA transfer length (in words) */
			QueueDMATransfer();
			SETW(d4, W(d4) + 0x80);
		} while (dbf(&d5));
	}
	/* BranchTo_loc_3FE5C: .skipMountainArt: */

	/* loc_3FE5C: .doCloudArt:
	 * Upload dynamic cloud art. */
	a1 = TempArray_LayerDef;
	SETW(d2, r16(Camera_X_pos));
	SETW(d2, -W(d2));
	SETW(d2, (s16)W(d2) >> 3);
	saved_a2 = a2;
	a0 = ArtUnc_HTZClouds;
	a2 = Chunk_Table + 0x7C00;
	d1 = 16 - 1;
	/* loc_3FE78: .cloudLoop: */
	do {
		bool carry;
		int row, i;

		SETW(d0, r16(a1));
		a1 += 2;
		SETW(d0, -W(d0));
		SETW(d0, W(d0) + W(d2));
		SETW(d0, W(d0) & 0x1F);
		carry = W(d0) & 1;
		SETW(d0, W(d0) >> 1);
		if (carry)
			SETW(d0, W(d0) + 0x200);
		a4 = a0 + EXT16(W(d0));
		SETW(d0, W(d0) >> 1);
		/* .even: / loc_3FEB4: .odd:
		 * The original has one copy of this loop that moves longwords and
		 * one that moves bytes, for odd source addresses. They copy the
		 * same four pixels on each of four rows. */
		for (row = 0; row < 4; row++) {
			for (i = 0; i < 4; i++) {
				w8(a2, r8(a4));
				a2 += 1;
				a4 += 1;
			}
			if (row < 3)
				a2 += 0x40 - 4;
		}
		a2 -= 0x40 * 3;
		a0 += 0x20;
	} while (dbf(&d1));
	/* loc_3FEEC: .done: */
	d1 = (Chunk_Table + 0x7C00) & 0xFFFFFF;
	SETW(d2, tiles_to_bytes(ArtTile_ArtUnc_HTZClouds));
	SETW(d3, 8 * 0x10); /* tiles_to_words(8): DMA transfer length (in words) */
	QueueDMATransfer();
	a2 = saved_a2;
	a3 += 2;
	Dynamic_Normal_customCounters();
}

void Dynamic_CNZ(void)
{
	if (r8(Current_Boss_ID) != 0)
		return;
	a2 = Animated_CNZ;
	if (r16(Two_player_mode) != 0)
		a2 = Animated_CNZ_2P;
	Dynamic_Normal();
}

void Dynamic_ARZ(void)
{
	if (r8(Current_Boss_ID) != 0)
		return;
	Dynamic_Normal();
}

void Dynamic_Normal(void)
{
	a3 = Anim_Counters;
	Dynamic_Normal_customCounters();
}

/* loc_3FF30: */
void Dynamic_Normal_customCounters(void)
{
	bool carry;

	SETW(d6, r16(a2)); /* Get number of scripts in list */
	a2 += 2;
	/* S&K checks for empty lists, here
	 *	bpl.s	.listnotempty	; If there are any, continue
	 *	rts
	 * .listnotempty: */

	/* loc_3FF32: .loop: */
	do {
		carry = r8(a3) < 1;
		w8(a3, r8(a3) - 1); /* Tick down frame duration */
		if (!carry)
			goto nextscript; /* If frame isn't over, move on to next script */

		/* .nextframe: */
		d0 = 0;
		SETB(d0, r8(a3 + 1));       /* Get current frame */
		if (B(d0) >= r8(a2 + 6)) {  /* Have we processed the last frame in the script? */
			d0 = 0;                 /* If so, reset to first frame */
			w8(a3 + 1, B(d0));      /* '' */
		}
		/* loc_3FF48: .notlastframe: */
		w8(a3 + 1, r8(a3 + 1) + 1); /* Consider this frame processed; set counter to next frame */
		w8(a3, r8(a2));             /* Set frame duration to global duration value */
		if ((s8)r8(a2) < 0) {
			/* If script uses per-frame durations, use those instead */
			SETW(d0, W(d0) + W(d0));
			w8(a3, r8(a2 + 9 + EXT16(W(d0)))); /* Set frame duration to current frame's duration value */
		}
		/* loc_3FF56: .globalduration:
		 * Prepare for DMA transfer */
		/* Get relative address of frame's art */
		SETB(d0, r8(a2 + 8 + EXT16(W(d0)))); /* Get tile ID */
		SETW(d0, W(d0) << 5);                /* Turn it into an offset */
		/* Get VRAM destination address */
		SETW(d2, r16(a2 + 4));
		/* Get ROM source address */
		d1 = r32(a2);                        /* Get start address of animated tile art */
		d1 &= 0xFFFFFF;
		d1 += d0;                            /* Offset into art, to get the address of new frame */
		/* Get size of art to be transferred */
		d3 = 0;
		SETB(d3, r8(a2 + 7));
		SETW(d3, W(d3) << 4);                /* Turn it into actual size (in words) */
		/* Use d1, d2 and d3 to queue art for transfer */
		QueueDMATransfer();

	/* loc_3FF78: */
	nextscript:
		SETB(d0, r8(a2 + 6));        /* Get total size of frame data */
		if ((s8)r8(a2) < 0)          /* Is per-frame duration data present? */
			SETB(d0, B(d0) + B(d0)); /* Double size to account for the additional frame duration data */
		/* loc_3FF82: .globalduration2: */
		SETB(d0, B(d0) + 1);
		SETW(d0, W(d0) & 0xFE);      /* Round to next even address, if it isn't already */
		a2 = a2 + 8 + EXT16(W(d0));  /* Advance to next script in list */
		a3 += 2;                     /* Advance to next script's slot in a3 (usually Anim_Counters) */
	} while (dbf(&d6));
}

/* loc_407C0: */
void PatchHTZTiles(void)
{
	/* When decompressed, 'ArtNem_HTZCliffs' will be $1800 bytes large. */
	a0 = ArtNem_HTZCliffs;
	a4 = Dynamic_Object_RAM_End - 0x1800;
	NemDecToRAM();
	a1 = Dynamic_Object_RAM_End - 0x1800;
	a4 = Dynamic_HTZ_offsets;
	d2 = 0;
	d4 = 8 - 1;

	/* loc_407DA: */
	do {
		d3 = 6 - 1;

		/* loc_407DC: */
		do {
			d0 = 0xFFFFFFFF;
			SETW(d0, r16(a4));
			a4 += 2;
			a2 = d0;
			d1 = 32 - 1;

			/* loc_407E4: */
			do {
				/* Copy four pixels. */
				w32(a2, r32(a1));
				a2 += 4;
				/* Clear the bytes in 'Object_RAM'. */
				w32(a1, d2);
				a1 += 4;
			} while (dbf(&d1));
		} while (dbf(&d3));
		a4 += 6 * 2;
	} while (dbf(&d4));
}
