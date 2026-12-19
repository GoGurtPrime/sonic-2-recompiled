/*
 * Services shared by all objects: moving by velocity, deleting an object
 * that has gone off screen, and finding a free object slot.
 * s2.asm: ObjectMoveAndFall, ObjectMove, MarkObjGone .. MarkObjGone_P2,
 * AllocateObject, AllocateObjectAfterCurrent, AllocateObject_2P.
 * (DeleteObject and DisplaySprite are in objects.c.)
 */
#include "s2.h"

/* $80+roundToNextMultiple(screen_width,$80)+$80
 * This gives an object $80 pixels of room offscreen before being unloaded
 * (the $80 is there to round up to the next chunk) */
#define OFFSCREEN_RANGE (0x80 + ((screen_width + 0x7F) & ~0x7F) + 0x80)

/* ---------------------------------------------------------------------------
 * Subroutine to make an object move and fall downward increasingly fast
 * This moves the object horizontally and vertically
 * and also applies gravity to its speed
 * ---------------------------------------------------------------------------
 * sub_16380: ObjectFall: */
void ObjectMoveAndFall(void)
{
	d2 = r32(a0 + x_pos);                     /* load x position */
	d3 = r32(a0 + y_pos);                     /* load y position */
	SETW(d0, r16(a0 + x_vel));                /* load x speed */
	d0 = EXT16(W(d0));
	d0 <<= 8;                                 /* shift velocity to line up with the middle 16 bits of the 32-bit position */
	d2 += d0;                                 /* add x speed to x position ; note this affects the subpixel position x_sub(a0) = 2+x_pos(a0) */
	SETW(d0, r16(a0 + y_vel));                /* load y speed */
	w16(a0 + y_vel, r16(a0 + y_vel) + 0x38);  /* increase vertical speed (apply gravity) */
	d0 = EXT16(W(d0));
	d0 <<= 8;                                 /* shift velocity to line up with the middle 16 bits of the 32-bit position */
	d3 += d0;                                 /* add old y speed to y position ; note this affects the subpixel position y_sub(a0) = 2+y_pos(a0) */
	w32(a0 + x_pos, d2);                      /* store new x position */
	w32(a0 + y_pos, d3);                      /* store new y position */
}

/* ---------------------------------------------------------------------------
 * Subroutine translating object speed to update object position
 * This moves the object horizontally and vertically
 * but does not apply gravity to it
 * ---------------------------------------------------------------------------
 * sub_163AC: SpeedToPos: */
void ObjectMove(void)
{
	d2 = r32(a0 + x_pos);       /* load x position */
	d3 = r32(a0 + y_pos);       /* load y position */
	SETW(d0, r16(a0 + x_vel));  /* load horizontal speed */
	d0 = EXT16(W(d0));
	d0 <<= 8;                   /* shift velocity to line up with the middle 16 bits of the 32-bit position */
	d2 += d0;                   /* add to x-axis position ; note this affects the subpixel position x_sub(a0) = 2+x_pos(a0) */
	SETW(d0, r16(a0 + y_vel));  /* load vertical speed */
	d0 = EXT16(W(d0));
	d0 <<= 8;                   /* shift velocity to line up with the middle 16 bits of the 32-bit position */
	d3 += d0;                   /* add to y-axis position ; note this affects the subpixel position y_sub(a0) = 2+y_pos(a0) */
	w32(a0 + x_pos, d2);        /* update x-axis position */
	w32(a0 + y_pos, d3);        /* update y-axis position */
}

/* The shared tail of every routine below: forget that the object was loaded,
 * so that it can respawn, and delete it. */
static void MarkGoneAndDelete(void)
{
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	if (B(d0) != 0) {
		u32 entry = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(entry, r8(entry) & ~0x80); /* bclr #7 */
	}
	DeleteObject();
}

/* ---------------------------------------------------------------------------
 * Routines to mark an enemy/monitor/ring/platform as destroyed
 * ---------------------------------------------------------------------------
 * input: a0 = the object
 * loc_163D2: */
void MarkObjGone(void)
{
	if (r16(Two_player_mode) != 0) { /* is it two player mode? */
		DisplaySprite();
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= OFFSCREEN_RANGE) {
		DisplaySprite();
		return;
	}
	MarkGoneAndDelete();
}

/* input: d0 = the object's x position
 * loc_1640A: */
void MarkObjGone2(void)
{
	if (r16(Two_player_mode) != 0) {
		DisplaySprite();
		return;
	}
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= OFFSCREEN_RANGE) {
		DisplaySprite();
		return;
	}
	MarkGoneAndDelete();
}

/* input: a0 = the object
 * does nothing instead of calling DisplaySprite in the case of no deletion
 * loc_1643E: */
void MarkObjGone3(void)
{
	if (r16(Two_player_mode) != 0)
		return;
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= OFFSCREEN_RANGE)
		return;
	MarkGoneAndDelete();
}

/* input: a0 = the object
 * loc_16472: */
void MarkObjGone_P1(void)
{
	if (r16(Two_player_mode) != 0) {
		MarkObjGone_P2();
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF80);
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= OFFSCREEN_RANGE) {
		DisplaySprite();
		return;
	}
	MarkGoneAndDelete();
}

/* input: a0 = the object
 * loc_164A6: */
void MarkObjGone_P2(void)
{
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) & 0xFF00);
	SETW(d1, W(d0));
	SETW(d0, W(d0) - r16(Camera_X_pos_coarse));
	if (W(d0) <= 0x300) {
		DisplaySprite();
		return;
	}
	SETW(d1, W(d1) - r16(Camera_X_pos_coarse_P2));
	if (W(d1) <= 0x300) {
		DisplaySprite();
		return;
	}
	MarkGoneAndDelete(); /* (ends in "bra.w DeleteObject ; useless branch...") */
}

/* ---------------------------------------------------------------------------
 * Single object loading subroutine
 * Find an empty object array
 * Returns true (the Z flag set in the original) if a free slot was found;
 * a1 is then its address.
 * ---------------------------------------------------------------------------
 * loc_17FDA: allocObject: SingleObjLoad: */
bool AllocateObject(void)
{
	a1 = Dynamic_Object_RAM; /* a1=object */
	SETW(d0, (Dynamic_Object_RAM_End - Dynamic_Object_RAM) / object_size - 1); /* search to end of table */
	if (r16(Two_player_mode) != 0)
		SETW(d0, (Dynamic_Object_RAM_2P_End - Dynamic_Object_RAM) / object_size - 1); /* search to $BF00 exclusive */
	do {
		if (r8(a1 + id) == 0) /* is object RAM slot empty? */
			return true;      /* if yes, branch */
		a1 += next_object;    /* load obj address ; goto next object RAM slot */
	} while (dbf(&d0));       /* repeat until end */
/* return_17FF8: */
	return false;
}

/* ---------------------------------------------------------------------------
 * Single object loading subroutine
 * Find an empty object array AFTER the current one in the table
 * Returns true (the Z flag set in the original) if a free slot was found;
 * a1 is then its address.
 * ---------------------------------------------------------------------------
 * loc_17FFA: allocObjectAfterCurrent: SingleObjLoad2: */
bool AllocateObjectAfterCurrent(void)
{
	bool borrow;

	a1 = a0;
	SETW(d0, W(Dynamic_Object_RAM_End)); /* $D000 */
	SETW(d0, W(d0) - W(a0));             /* subtract current object location */
	SETW(d0, W(d0) >> object_size_bits); /* divide by $40 */
	borrow = W(d0) < 1;
	SETW(d0, W(d0) - 1);                 /* keep from going over the object zone */
	if (borrow)
		return false;
	do {
		if (r8(a1 + id) == 0) /* is object RAM slot empty? */
			return true;      /* if yes, branch */
		a1 += next_object;    /* load obj address ; goto next object RAM slot */
	} while (dbf(&d0));       /* repeat until end */
/* return_18014: */
	return false;
}

/* ---------------------------------------------------------------------------
 * Single object loading subroutine
 * Find an empty object at or within < 12 slots after a3
 * Returns true (the Z flag set in the original) if a free slot was found;
 * a1 is then its address.
 * ---------------------------------------------------------------------------
 * loc_18016: SingleObjLoad3: */
bool AllocateObject_2P(void)
{
	a1 = a3;
	SETW(d0, 12 - 1);
	do {
		if (r8(a1 + id) == 0) /* is object RAM slot empty? */
			return true;      /* if yes, branch */
		a1 += next_object;    /* load obj address ; goto next object RAM slot */
	} while (dbf(&d0));       /* repeat until end */
/* return_18028: */
	return false;
}
