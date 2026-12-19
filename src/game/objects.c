/*
 * The object system: running every object's code each frame, and the small
 * services objects share. s2.asm: RunObjects .. RunObjectDisplayOnly,
 * DeleteObject .. AnimateSprite, Adjust2PArtPointer, LoadSubObject.
 */
#include "s2.h"

static void RunObject(void);
static void RunObjectsWhenPlayerIsDead(void);
static void RunObjectDisplayOnly(void);

/* ---------------------------------------------------------------------------
 * Calls into code by ROM address
 *
 * The game keeps code pointers in ROM tables (Obj_Index) and in RAM, and
 * calls through them. Those pointers stay as the original ROM addresses, so
 * a dynamic call looks the address up here to find the translated routine.
 * --------------------------------------------------------------------------- */
void call_rom(u32 address)
{
	/* rom_routines is generated from the routines that exist in src/game
	 * (see tools/gen_symbols.py), sorted by address. */
	unsigned low = 0, high = rom_routine_count;
	while (low < high) {
		unsigned middle = (low + high) / 2;
		if (rom_routines[middle].address == address) {
			rom_routines[middle].function();
			return;
		}
		if (rom_routines[middle].address < address)
			low = middle + 1;
		else
			high = middle;
	}
	not_yet_code(address);
}

/* -------------------------------------------------------------------------------
 * This runs the code of all the objects that are in Object_RAM
 * -------------------------------------------------------------------------------
 * sub_15F9C: ObjectsLoad: */
void RunObjects(void)
{
	if (r8(Teleport_flag) != 0)
		return;
	a0 = Object_RAM; /* a0=object */

	d7 = (Object_RAM_End - Object_RAM) / object_size - 1; /* run the first $80 objects out of levels */
	d0 = 0;
	if (r8(Game_Mode) != GameModeID_Demo        /* demo mode? */
	    && r8(Game_Mode) != GameModeID_Level) { /* regular level mode? */
		RunObject(); /* if not in a level, branch to RunObject */
		return;
	}
	SETW(d7, (LevelOnly_Object_RAM_End - Object_RAM) / object_size - 1); /* run the first $90 objects in levels */
	if (r16(Two_player_mode) != 0) {
		RunObject(); /* if in 2 player competition mode, branch to RunObject */
		return;
	}

	if (r8(MainCharacter + routine) >= 6) {
		RunObjectsWhenPlayerIsDead(); /* if dead, branch */
		return;
	}
	RunObject();
}

/* -------------------------------------------------------------------------------
 * This is THE place where each individual object's code gets called from
 * -------------------------------------------------------------------------------
 * sub_15FCC: */
static void RunObject(void)
{
	do {
		SETB(d0, r8(a0 + id)); /* get the object's ID */
		if (B(d0) != 0) {      /* if it's obj00, skip it */
			SETW(d0, W(d0) + W(d0));
			SETW(d0, W(d0) + W(d0)); /* d0 = object ID * 4 */
			a1 = r32(Obj_Index - 4 + EXT16(W(d0))); /* load the address of the object's code */
			call_rom(a1); /* dynamic call! to one of the the entries in Obj_Index */
			d0 = 0;
		}

		/* loc_15FDC: RunNextObject: */
		a0 += next_object; /* load 0bj address */
	} while (dbf(&d7));
}

/* ---------------------------------------------------------------------------
 * this skips certain objects to make enemies and things pause when Sonic dies
 * loc_15FE6: */
static void RunObjectsWhenPlayerIsDead(void)
{
	d7 = (Reserved_Object_RAM_End - Reserved_Object_RAM) / object_size - 1;
	RunObject(); /* run the first $10 objects normally */
	d7 = (Dynamic_Object_RAM_End - Dynamic_Object_RAM) / object_size - 1;
	RunObjectDisplayOnly(); /* all objects in this range are paused */
	d7 = (LevelOnly_Object_RAM_End - LevelOnly_Object_RAM) / object_size - 1;
	RunObject(); /* run the last $10 objects normally */
}

/* sub_15FF2: */
static void RunObjectDisplayOnly(void)
{
	do {
		d0 = 0;
		/* This check prevent objects that don't exist from being displayed. */
		SETB(d0, r8(a0 + id)); /* get the object's ID */
		if (B(d0) != 0         /* if it's obj00, skip it */
		    /* This check prevents objects that do exist, but haven't been initialised yet, from being displayed. */
		    && (r8(a0 + render_flags) & (1 << render_flags_on_screen))) { /* was the object displayed on the previous frame? */
			if (fix.dead_multisprite_layer
			    && (r8(a0 + render_flags) & (1 << render_flags_multi_sprite))) { /* Is this a multi-sprite object? */
				/* If this is a multi-sprite object, then we cannot use its 'priority'
				 * value to display it as it's being used for coordinate data.
				 * In theory, this means that calls to 'DisplaySprite' here could
				 * overflow the 'Object_Display_Lists' buffer and write to 'Object_RAM'
				 * instead, which could be quite disasterous. However, I don't think
				 * it's possible for an object to have a Y coordinate higher than
				 * $7FF, so, in practice, the overflow never occurs. Still, it can
				 * result in objects displaying on a random layer. The best we can do
				 * is force them to display on a certain layer consistently. */
				SETW(d0, object_display_list_size * 4); /* display using a hardcoded priority of 4. */
				DisplaySprite3();
			} else {
				DisplaySprite();
			}
		}
		a0 += next_object; /* load 0bj address */
	} while (dbf(&d7));
}

/* ---------------------------------------------------------------------------
 * Subroutine to delete an object
 * ---------------------------------------------------------------------------
 * freeObject: */
void DeleteObject(void)
{
	a1 = a0;
	DeleteObject2();
}

/* sub_164E8: */
void DeleteObject2(void)
{
	d1 = 0;

	d0 = bytesToLcnt(next_object); /* we want to clear up to the next object */
	/* delete the object by setting all of its bytes to 0 */
	do {
		w32(a1, d1);
		a1 += 4;
	} while (dbf(&d0));
	if (object_size & 3) {
		w16(a1, W(d1));
		a1 += 2;
	}
}

/* The eight display lists are indexed by the top bits of `priority`. */
#define DISPLAY_LIST_MASK (((1 << total_object_display_lists_bits) - 1) << object_display_list_size_bits)

/* ---------------------------------------------------------------------------
 * Subroutine to display a sprite/object, when a0 is the object RAM
 * ---------------------------------------------------------------------------
 * sub_164F4: */
void DisplaySprite(void)
{
	a1 = Object_Display_Lists;
	SETW(d0, r16(a0 + priority));
	SETW(d0, W(d0) >> (8 - object_display_list_size_bits));
	SETW(d0, W(d0) & DISPLAY_LIST_MASK);
	a1 += EXT16(W(d0));
	if (r16(a1) >= object_display_list_size - 2)
		return;
	w16(a1, r16(a1) + 2);
	a1 += EXT16(r16(a1));
	w16(a1, W(a0));
}

/* ---------------------------------------------------------------------------
 * Subroutine to display a sprite/object, when a1 is the object RAM
 * ---------------------------------------------------------------------------
 * sub_16512: */
void DisplaySprite2(void)
{
	a2 = Object_Display_Lists;
	SETW(d0, r16(a1 + priority));
	SETW(d0, W(d0) >> (8 - object_display_list_size_bits));
	SETW(d0, W(d0) & DISPLAY_LIST_MASK);
	a2 += EXT16(W(d0));
	if (r16(a2) >= object_display_list_size - 2)
		return;
	w16(a2, r16(a2) + 2);
	a2 += EXT16(r16(a2));
	w16(a2, W(a1));
}

/* ---------------------------------------------------------------------------
 * Subroutine to display a sprite/object, when a0 is the object RAM
 * and d0 is already priority*$80
 * ---------------------------------------------------------------------------
 * loc_16530: */
void DisplaySprite3(void)
{
	a1 = Object_Display_Lists;
	a1 += EXT16(W(d0));
	if (r16(a1) >= object_display_list_size - 2)
		return;
	w16(a1, r16(a1) + 2);
	a1 += EXT16(r16(a1));
	w16(a1, W(a0));
}

/* ---------------------------------------------------------------------------
 * Subroutine to animate a sprite using an animation script
 * ---------------------------------------------------------------------------
 * sub_16544: */
void AnimateSprite(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + anim));           /* move animation number to d0 */
	if (B(d0) != r8(a0 + prev_anim)) { /* is animation set to change? */
		w8(a0 + prev_anim, B(d0));     /* set prev anim to current current */
		w8(a0 + anim_frame, 0);        /* reset animation */
		w8(a0 + anim_frame_duration, 0); /* reset frame duration */
	}
	/* loc_16560: Anim_Run: */
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1); /* subtract 1 from frame duration */
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return; /* if time remains, branch */
	SETW(d0, W(d0) + W(d0));
	a1 += EXT16(r16(a1 + EXT16(W(d0)))); /* calculate address of appropriate animation script */
	w8(a0 + anim_frame_duration, r8(a1)); /* load frame duration */
	d1 = 0;
	SETB(d1, r8(a0 + anim_frame));            /* load current frame number */
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));      /* read sprite number from script */
	if ((s8)B(d0) < 0)
		goto Anim_End_FF; /* if animation is complete, branch */

/* loc_1657C: */
Anim_Next:
	SETB(d0, B(d0) & 0x7F);           /* clear sign bit */
	w8(a0 + mapping_frame, B(d0));    /* load sprite number */

	SETB(d1, r8(a0 + status));                                               /* match the orientation dictated by the object */
	SETB(d1, B(d1) & (1 << status_npc_x_flip | 1 << status_npc_y_flip));     /* with the orientation used by the object engine */
	w8(a0 + render_flags, r8(a0 + render_flags) & ~(1 << render_flags_x_flip | 1 << render_flags_y_flip));
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d1));

	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1); /* next frame number */
	/* return_1659A: Anim_Wait: */
	return;

/* loc_1659C: */
Anim_End_FF:
	SETB(d0, B(d0) + 1); /* is the end flag = $FF? */
	if (B(d0) != 0)
		goto Anim_End_FE;          /* if not, branch */
	w8(a0 + anim_frame, 0);        /* restart the animation */
	SETB(d0, r8(a1 + 1));          /* read sprite number */
	goto Anim_Next;

/* loc_165AC: */
Anim_End_FE:
	SETB(d0, B(d0) + 1); /* is the end flag = $FE? */
	if (B(d0) != 0)
		goto Anim_End_FD;                      /* if not, branch */
	SETB(d0, r8(a1 + 2 + EXT16(W(d1))));       /* read the next byte in the script */
	w8(a0 + anim_frame, r8(a0 + anim_frame) - B(d0)); /* jump back d0 bytes in the script */
	SETB(d1, B(d1) - B(d0));
	SETB(d0, r8(a1 + 1 + EXT16(W(d1))));       /* read sprite number */
	goto Anim_Next;

/* loc_165C0: */
Anim_End_FD:
	SETB(d0, B(d0) + 1); /* is the end flag = $FD? */
	if (B(d0) != 0)
		goto Anim_End_FC;                         /* if not, branch */
	w8(a0 + anim, r8(a1 + 2 + EXT16(W(d1))));     /* read next byte, run that animation */
	return;

/* loc_165CC: */
Anim_End_FC:
	SETB(d0, B(d0) + 1); /* is the end flag = $FC? */
	if (B(d0) != 0)
		goto Anim_End_FB;                     /* if not, branch */
	w8(a0 + routine, r8(a0 + routine) + 2);   /* jump to next routine */
	w8(a0 + anim_frame_duration, 0);
	w8(a0 + anim_frame, r8(a0 + anim_frame) + 1);
	return;

/* loc_165E0: */
Anim_End_FB:
	SETB(d0, B(d0) + 1); /* is the end flag = $FB? */
	if (B(d0) != 0)
		goto Anim_End_FA;             /* if not, branch */
	w8(a0 + anim_frame, 0);           /* reset animation */
	w8(a0 + routine_secondary, 0);    /* reset 2nd routine counter */
	return;

/* loc_165F0: */
Anim_End_FA:
	SETB(d0, B(d0) + 1); /* is the end flag = $FA? */
	if (B(d0) != 0)
		goto Anim_End_F9; /* if not, branch */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* jump to next routine */
	return;

/* loc_165FA: */
Anim_End_F9:
	SETB(d0, B(d0) + 1); /* is the end flag = $F9? */
	if (B(d0) != 0)
		return; /* if not, branch */
	w8(a0 + obj89_arrow_routine, r8(a0 + obj89_arrow_routine) + 2);
}

/* adjust art pointer of object at a0 for 2-player mode
 * sub_16D6E: */
void Adjust2PArtPointer(void)
{
	if (r16(Two_player_mode) == 0)
		return;
	SETW(d0, r16(a0 + art_tile));
	SETW(d0, W(d0) & tile_mask);
	SETW(d0, W(d0) >> 1);
	w16(a0 + art_tile, r16(a0 + art_tile) & nontile_mask);
	w16(a0 + art_tile, r16(a0 + art_tile) + W(d0));
}

/* adjust art pointer of object at a1 for 2-player mode
 * sub_16D8A: */
void Adjust2PArtPointer2(void)
{
	if (r16(Two_player_mode) == 0)
		return;
	SETW(d0, r16(a1 + art_tile));
	SETW(d0, W(d0) & tile_mask);
	SETW(d0, W(d0) >> 1);
	w16(a1 + art_tile, r16(a1 + art_tile) & nontile_mask);
	w16(a1 + art_tile, r16(a1 + art_tile) + W(d0));
}

/* ---------------------------------------------------------------------------
 * LoadSubObject
 * loads information from a sub-object into this object a0
 * ---------------------------------------------------------------------------
 *
 * table that maps from the subtype ID to which address to load the data from
 * the format of the data there is
 *	dc.l Pointer_To_Sprite_Mappings
 *	dc.w VRAM_Location
 *	dc.b render_flags, priority, width_pixels, collision_flags
 *
 * for whatever reason, only Obj8C and later have entries in this table
 *
 * loc_365F4: */
void LoadSubObject(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + subtype));
	LoadSubObject_Part2();
}

/* loc_365FA: */
void LoadSubObject_Part2(void)
{
	SETW(d0, r16(SubObjData_Index + EXT16(W(d0))));
	a1 = SubObjData_Index + EXT16(W(d0));
	LoadSubObject_Part3();
}

/* loc_36602: */
void LoadSubObject_Part3(void)
{
	w32(a0 + mappings, r32(a1));
	a1 += 4;
	w16(a0 + art_tile, r16(a1));
	a1 += 2;
	Adjust2PArtPointer();
	SETB(d0, r8(a1));
	a1 += 1;
	w8(a0 + render_flags, r8(a0 + render_flags) | B(d0));
	w8(a0 + priority, r8(a1));
	a1 += 1;
	w8(a0 + width_pixels, r8(a1));
	a1 += 1;
	w8(a0 + collision_flags, r8(a1));
	w8(a0 + routine, r8(a0 + routine) + 2);
}
