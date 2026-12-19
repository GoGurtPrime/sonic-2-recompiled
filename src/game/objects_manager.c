/*
 * The objects manager: loads the level's objects from its object placement
 * list as the camera approaches them. s2.asm: ObjectsManager (loc_17AA4) ..
 * ChkLoadObj_2P.
 */
#include "s2.h"

static void ObjectsManager_Init(void);
static void ObjectsManager_Main(void);
static void ObjectsManager_GoingForward(void);
static bool ChkLoadObj(void);
static void ObjectsManager_2P_Run(void);
static void ObjMan2P_GoingForward(void);
static bool ChkLoadObj_2P(void);

/* ---------------------------------------------------------------------------
 * Objects Manager
 * Subroutine that keeps track of any objects that need to remember
 * their state, such as monitors or enemies.
 *
 * input variables:
 *  -none-
 *
 * writes:
 *  d0, d1
 *  d2 = respawn index of object to load
 *  d6 = camera position
 *
 *  a0 = address in object placement list
 *  a2 = respawn table
 * ---------------------------------------------------------------------------
 * loc_17AA4 */
void ObjectsManager(void)
{
	u16 state;

	d0 = 0;
	SETB(d0, r8(Obj_placement_routine));
	state = W(d0);
	SETW(d0, r16(ObjectsManager_States + EXT16(W(d0))));
	switch (state) {
	case 0: ObjectsManager_Init(); break;
	case 2: ObjectsManager_Main(); break;
	case 4: ObjectsManager_2P_Main(); break;
	default: not_yet_fatal("ObjectsManager: routine outside ObjectsManager_States");
	}
}

/* loc_17AB8 */
static void ObjectsManager_Init(void)
{
	bool carry;

	w8(Obj_placement_routine, r8(Obj_placement_routine) + 2);
	SETW(d0, r16(Current_ZoneAndAct));  /* If level == $0F01 (ARZ 2)... */
	SETB(d0, B(d0) >> 1 | B(d0) << 7);  /* then this yields $0F80... */
	SETW(d0, W(d0) >> 6);               /* and this yields $003E. */
	a0 = Off_Objects;                   /* Next, we load the first pointer in the object layout list pointer index, */
	a1 = a0;                            /* then copy it for quicker use later. */
	a0 += EXT16(r16(a0 + EXT16(W(d0)))); /* (Point1 * 2) + $003E */
	if (r16(Two_player_mode) != 0                 /* skip if not in 2-player vs mode */
	    && r8(Current_Zone) == casino_night_zone) { /* skip if not Casino Night Zone */
		a0 = Objects_CNZ1_2P;           /* CNZ 1 2-player object layout */
		if (r8(Current_Act) != 0)       /* skip if not past act 1 */
			a0 = Objects_CNZ2_2P;       /* CNZ 2 2-player object layout */
	}
	/* initialize each object load address with the first object in the layout */
	w32(Obj_load_addr_right, a0);
	w32(Obj_load_addr_left, a0);
	w32(Obj_load_addr_right_P2, a0);
	w32(Obj_load_addr_left_P2, a0);
	a2 = Object_Respawn_Table;
	w16(a2, 0x0101); /* the first two bytes are not used as respawn values */
	a2 += 2;
	/* instead, they are used to keep track of the current respawn indexes */
	if (fix.respawn_table_clear_overrun) {
		SETW(d0, bytesToLcnt(Obj_respawn_data_End - Obj_respawn_data)); /* set loop counter */
	} else {
		/* This clears longwords, but the loop counter is measured in words!
		 * This causes $17C bytes to be cleared instead of $BE. */
		SETW(d0, bytesToWcnt(Obj_respawn_data_End - Obj_respawn_data)); /* set loop counter */
	}
	do {
		w32(a2, 0); /* loop clears all other respawn values */
		a2 += 4;
	} while (dbf(&d0));
	if (fix.respawn_table_clear_overrun) {
		/* Clear the last word, since the above loop only does longwords. */
		if ((Obj_respawn_data_End - Obj_respawn_data) & 2) {
			w16(a2, 0);
			a2 += 2;
		}
	}

	a2 = Obj_respawn_index; /* reset a2 */
	d2 = 0;
	SETW(d6, r16(Camera_X_pos));
	carry = W(d6) < 0x80;
	SETW(d6, W(d6) - 0x80); /* look one chunk to the left */
	if (carry)              /* if the result was negative, */
		d6 = 0;             /* cap at zero */
	SETW(d6, W(d6) & 0xFF80); /* limit to increments of $80 (width of a chunk) */
	a0 = r32(Obj_load_addr_right); /* load address of object placement list */

	/* at the beginning of a level this gives respawn table entries to any object that is one chunk
	 * behind the left edge of the screen that needs to remember its state (Monitors, Badniks, etc.) */
	while (W(d6) > r16(a0)) {      /* is object's x position >= d6? if yes, branch */
		if ((s8)r8(a0 + 2) < 0) {  /* does the object get a respawn table entry? */
			SETB(d2, r8(a2));
			w8(a2, r8(a2) + 1);    /* respawn index of next object to the right */
		}
		a0 += 6;                   /* next object */
	}

/* loc_17B3E: */
	w32(Obj_load_addr_right, a0); /* remember rightmost object that has been processed, so far (we still need to look forward) */
	w32(Obj_load_addr_right_P2, a0);
	a0 = r32(Obj_load_addr_left); /* reset a0 */
	carry = W(d6) < 0x80;
	SETW(d6, W(d6) - 0x80);       /* look even farther left (any object behind this is out of range) */
	if (!carry) {                 /* branch, if camera position would be behind level's left boundary */
		/* count how many objects are behind the screen that are not in range and need to remember their state */
		while (W(d6) > r16(a0)) {     /* is object's x position >= d6? if yes, branch */
			if ((s8)r8(a0 + 2) < 0)   /* does the object get a respawn table entry? */
				w8(a2 + 1, r8(a2 + 1) + 1); /* respawn index of current object to the left */
			a0 += 6;
		}                             /* continue with next object */
	}

/* loc_17B62: */
	w32(Obj_load_addr_left, a0); /* remember current object from the left */
	w32(Obj_load_addr_left_P2, a0);
	w16(Camera_X_pos_last, 0xFFFF); /* make sure ObjectsManager_GoingForward is run */
	w16(Camera_X_pos_last_P2, 0xFFFF);
	if (r16(Two_player_mode) == 0) { /* is it two player mode? */
		ObjectsManager_Main();       /* if not, branch */
		return;
	}
	w8(Obj_placement_routine, r8(Obj_placement_routine) + 2);
	ObjectsManager_2P_Init();
}

/* loc_17B84 */
static void ObjectsManager_Main(void)
{
	bool carry;

	SETW(d1, r16(Camera_X_pos));
	SETW(d1, W(d1) - 0x80);
	SETW(d1, W(d1) & 0xFF80);
	w16(Camera_X_pos_coarse, W(d1));

	a2 = Obj_respawn_index;
	d2 = 0;
	SETW(d6, r16(Camera_X_pos));
	SETW(d6, W(d6) & 0xFF80);
	if (W(d6) == r16(Camera_X_pos_last)) /* is the X range the same as last time? */
		return;                          /* if yes, branch (rts) */
	if ((s16)W(d6) >= (s16)r16(Camera_X_pos_last)) { /* if new pos is greater than old pos, branch */
		ObjectsManager_GoingForward();
		return;
	}
	/* if the player is moving back */
/* ObjectsManager_GoingBackward: */
	w16(Camera_X_pos_last, W(d6)); /* remember current position for next time */

	a0 = r32(Obj_load_addr_left);  /* get current object from the left */
	carry = W(d6) < 0x80;
	SETW(d6, W(d6) - 0x80);        /* look one chunk to the left */
	if (carry)                     /* branch, if camera position would be behind level's left boundary */
		goto done1;

nextObject1:
	/* load all objects left of the screen that are now in range */
	if ((s16)W(d6) >= (s16)r16(a0 - 6)) /* is the previous object's X pos less than d6? */
		goto done1;                     /* if it is, branch */
	a0 -= 6;                            /* get object's address */
	if ((s8)r8(a0 + 2) < 0) {           /* does the object get a respawn table entry? */
		w8(a2 + 1, r8(a2 + 1) - 1);     /* respawn index of this object */
		SETB(d2, r8(a2 + 1));
	}
/* .noRespawn1: */
	if (ChkLoadObj()) {                 /* load object */
		a0 -= 6;
		goto nextObject1;               /* continue with previous object */
	}
/* .fullSST: branch, if SST is full */
	/* undo a few things, if the object couldn't load */
	if ((s8)r8(a0 + 2) < 0)             /* does the object get a respawn table entry? */
		w8(a2 + 1, r8(a2 + 1) + 1);     /* since we didn't load the object, undo last change */
/* .noRespawn3: */
	a0 += 6;                            /* go back to last object */

/* loc_17BE6: */
done1:
	w32(Obj_load_addr_left, a0);    /* remember current object from the left */
	a0 = r32(Obj_load_addr_right);  /* get next object from the right */
	SETW(d6, W(d6) + 0x300);        /* look two chunks beyond the right edge of the screen */

	/* .nextObject2:
	 * subtract number of objects that have been moved out of range (from the right side) */
	while (!((s16)W(d6) > (s16)r16(a0 - 6))) { /* is the previous object's X pos less than d6? if it is, branch */
		if ((s8)r8(a0 - 4) < 0)     /* does the previous object get a respawn table entry? */
			w8(a2, r8(a2) - 1);     /* respawn index of next object to the right */
		a0 -= 6;
	}                               /* continue with previous object */
/* loc_17C04: .done2: */
	w32(Obj_load_addr_right, a0);   /* remember next object from the right */
}

static void ObjectsManager_GoingForward(void)
{
	bool carry;

	w16(Camera_X_pos_last, W(d6));

	a0 = r32(Obj_load_addr_right); /* get next object from the right */
	SETW(d6, W(d6) + 0x280);       /* look two chunks forward */

	/* .nextObject1:
	 * load all objects right of the screen that are now in range */
	for (;;) {
		if (W(d6) <= r16(a0))      /* is object's x position >= d6? */
			break;                 /* if yes, branch */
		if ((s8)r8(a0 + 2) < 0) {  /* does the object get a respawn table entry? */
			SETB(d2, r8(a2));      /* respawn index of this object */
			w8(a2, r8(a2) + 1);    /* respawn index of next object to the right */
		}
		if (!ChkLoadObj())         /* load object (and get address of next object) */
			break;                 /* continue loading objects, if the SST isn't full */
	}

/* loc_17C2A: .done1: */
	w32(Obj_load_addr_right, a0);  /* remember next object from the right */
	a0 = r32(Obj_load_addr_left);  /* get current object from the left */
	carry = W(d6) < 0x300;
	SETW(d6, W(d6) - 0x300);       /* look one chunk behind the left edge of the screen */
	if (!carry) {                  /* branch, if camera position would be behind level's left boundary */
		/* subtract number of objects that have been moved out of range (from the left) */
		while (W(d6) > r16(a0)) {  /* is object's x position >= d6? if yes, branch */
			if ((s8)r8(a0 + 2) < 0) /* does the object get a respawn table entry? */
				w8(a2 + 1, r8(a2 + 1) + 1); /* respawn index of next object to the left */
			a0 += 6;
		}                          /* continue with previous object */
	}
/* loc_17C4A: .done2: */
	w32(Obj_load_addr_left, a0);   /* remember current object from the left */
/* ObjectsManager_SameXRange: */
}

/* ---------------------------------------------------------------------------
 * Subroutine to check if an object needs to be loaded.
 *
 * input variables:
 *  d2 = respawn index of object to be loaded
 *
 *  a0 = address in object placement list
 *  a2 = object respawn table
 *
 * writes:
 *  d0, d1
 *  a1 = object
 *
 * Returns the zero flag: true if the manager can keep going, false if there
 * is no room left for the object.
 * ---------------------------------------------------------------------------
 * loc_17F36: */
static bool ChkLoadObj(void)
{
	if ((s8)r8(a0 + 2) < 0) { /* does the object get a respawn table entry? */
		u32 entry = a2 + 2 + EXT16(W(d2));
		u8 value = r8(entry);
		w8(entry, value | 0x80); /* mark object as loaded */
		if (value & 0x80) {      /* branch if it wasn't already loaded */
			a0 += 6; /* next object */
			d0 = 0;  /* let the objects manager know that it can keep going */
			return true;
		}
	}
	if (!AllocateObject()) /* find empty slot */
		return false;      /* branch, if there is no room left in the SST */
	w16(a1 + x_pos, r16(a0));
	a0 += 2;
	SETW(d0, r16(a0)); /* there are three things stored in this word */
	a0 += 2;
	if ((s16)W(d0) < 0) /* branch, if the object doesn't get a respawn table entry */
		w8(a1 + respawn_index, B(d2));
	SETW(d1, W(d0));           /* copy for later */
	SETW(d0, W(d0) & 0xFFF);   /* get y-position */
	w16(a1 + y_pos, W(d0));
	SETW(d1, W(d1) << (render_flags_y_flip + 2) | W(d1) >> (16 - (render_flags_y_flip + 2))); /* adjust bits */
	SETB(d1, B(d1) & (1 << render_flags_x_flip | 1 << render_flags_y_flip)); /* get render flags */
	w8(a1 + render_flags, B(d1));
	w8(a1 + status, B(d1));
	w8(a1 + id, r8(a0)); /* load obj */
	a0 += 1;
	w8(a1 + subtype, r8(a0));
	a0 += 1;
	d0 = 0;
	return true;
}

/* loc_17C50 */
void ObjectsManager_2P_Init(void)
{
	/* Reset all of the 2P object manager variables to $FF. */
	d0 = (u32)-1;

	/* (an unrolled loop of instructions in the original) */
	{
		u32 clear_at = 0;
		for (u32 n = (Object_manager_2P_RAM_End - Object_manager_2P_RAM) / 4; n; n--) {
			w32(Object_manager_2P_RAM + clear_at, d0);
			clear_at += 4;
		}
		if ((Object_manager_2P_RAM_End - Object_manager_2P_RAM) & 2) {
			w16(Object_manager_2P_RAM + clear_at, W(d0));
			clear_at += 2;
		}
		if ((Object_manager_2P_RAM_End - Object_manager_2P_RAM) & 1)
			w8(Object_manager_2P_RAM + clear_at, B(d0));
	}

	w16(Camera_X_pos_last, 0);
	w16(Camera_X_pos_last_P2, 0);
	a2 = Obj_respawn_index;
	w16(Obj_respawn_index_P2, r16(a2)); /* mirrior first two bytes (respawn indices) for player 2(?) */
	d2 = 0;
	/* run initialization for player 1 */
	a5 = Obj_respawn_index;
	a4 = Object_Manager_Addresses;
	a1 = Player_1_loaded_object_blocks; /* = -1, -1, -1 */
	a6 = Player_2_loaded_object_blocks; /* = -1, -1, -1 */
	d6 = (u32)-2;
	ObjMan2P_GoingForward();
	a1 = Player_1_loaded_object_blocks;
	d6 = (u32)-1;
	ObjMan2P_GoingForward();
	a1 = Player_1_loaded_object_blocks;
	d6 = 0;
	ObjMan2P_GoingForward();
	/* run initialization for player 2 */
	a5 = Obj_respawn_index_P2;
	a4 = Object_Manager_Addresses_P2;
	a1 = Player_2_loaded_object_blocks;
	a6 = Player_1_loaded_object_blocks;
	d6 = (u32)-2;
	ObjMan2P_GoingForward();
	a1 = Player_2_loaded_object_blocks;
	d6 = (u32)-1;
	ObjMan2P_GoingForward();
	a1 = Player_2_loaded_object_blocks;
	d6 = 0;
	ObjMan2P_GoingForward();

	ObjectsManager_2P_Main();
}

/* loc_17CCC */
void ObjectsManager_2P_Main(void)
{
	SETW(d1, r16(Camera_X_pos));
	SETW(d1, W(d1) & 0xFF00);
	w16(Camera_X_pos_coarse, W(d1));

	SETW(d1, r16(Camera_X_pos_P2));
	SETW(d1, W(d1) & 0xFF00);
	w16(Camera_X_pos_coarse_P2, W(d1));

	SETB(d6, r8(Camera_X_pos)); /* get upper byte of camera positon */
	SETW(d6, W(d6) & 0xFF);
	SETW(d0, r16(Camera_X_pos_last));
	if (W(d6) != r16(Camera_X_pos_last)) { /* is the X range the same as last time? */
		w16(Camera_X_pos_last, W(d6));     /* remember current position for next time */
		a5 = Obj_respawn_index;
		a4 = Object_Manager_Addresses;
		a1 = Player_1_loaded_object_blocks;
		a6 = Player_2_loaded_object_blocks;
		ObjectsManager_2P_Run();
	}
	SETB(d6, r8(Camera_X_pos_P2)); /* get upper byte of camera positon */
	SETW(d6, W(d6) & 0xFF);
	SETW(d0, r16(Camera_X_pos_last_P2));
	if (W(d6) == r16(Camera_X_pos_last_P2)) /* is the X range the same as last time? */
		return;                             /* if yes, branch (rts) */
	w16(Camera_X_pos_last_P2, W(d6));
	a5 = Obj_respawn_index_P2;
	a4 = Object_Manager_Addresses_P2;
	a1 = Player_2_loaded_object_blocks;
	a6 = Player_1_loaded_object_blocks;
	ObjectsManager_2P_Run();
}

static void ObjectsManager_2P_Run(void)
{
	a2 = Obj_respawn_index;
	d2 = 0;
	if (W(d6) == W(d0)) /* is the X range the same as last time? */
		return;         /* if yes, branch (rts) */
	if ((s16)W(d6) >= (s16)W(d0)) { /* if new pos is greater than old pos, branch */
		ObjMan2P_GoingForward();
		return;
	}
	/* if the player is moving back */

/* ObjMan2P_GoingBackward: */
	/* Slide the object block indices to the right, and insert the new object block at the left. */
	SETB(d2, r8(a1 + 2));
	w8(a1 + 2, r8(a1 + 1));
	w8(a1 + 1, r8(a1));
	w8(a1, B(d6));
	/* d2 now hold the index of the object block to be unloaded, which was pushed out of the right side. */

	/* Check if the other player has the to-be-unloaded object block loaded. */
	if (B(d2) == r8(a6) || B(d2) == r8(a6 + 1) || B(d2) == r8(a6 + 2)) {
		/* .blockNeededByOtherPlayer: */
		ObjectsManager_2P_FindEmptyObjectBlock();
	} else {
		/* If the other player does not have this object block loaded, then we're free to unload it. */
		ObjectsManager_2P_UnloadObjectBlock();
	}
/* loc_17D70: .haveEmptyObjectBlock: */
	if (ObjectsManager_2P_IsObjectBlockAlreadyLoaded()) {
		/* Block is already loaded: just update the pointer and respawn index without actually loading anything. */
		a0 = r32(a4 + 4);

		/* .nextObject1: */
		while (B(d6) == r8(a0 - 6)) {   /* is the previous object's X pos less than d6? */
			if ((s8)r8(a0 - 4) < 0)     /* does the previous object get a respawn table entry? */
				w8(a5 + 1, r8(a5 + 1) - 1); /* respawn index of next object to the left */
			a0 -= 6;
		}                               /* continue with previous object */
		/* loc_17D8E: .done1: */
		w32(a4 + 4, a0); /* remember next object from the right */
		goto unloadObjects;
	}

/* loc_17D94: .blockNotAlreadyLoaded: */
	/* Block is not already loaded: load all of the objects in the block. */
	a0 = r32(a4 + 4);

	/* Mark object block as occupied. */
	w8(a1, B(d6));

nextObject2:
	/* load all objects left of the screen that are now in range */
	if (B(d6) != r8(a0 - 6))        /* is the previous object's X pos less than d6? */
		goto done2;                 /* if it is, branch */
	a0 -= 6;                        /* get object's address */
	if ((s8)r8(a0 + 2) < 0) {       /* does the object get a respawn table entry? */
		w8(a5 + 1, r8(a5 + 1) - 1); /* respawn index of this object */
		SETB(d2, r8(a5 + 1));
	}
	if (ChkLoadObj_2P()) {          /* load object */
		a0 -= 6;
		goto nextObject2;           /* continue with previous object */
	}
/* loc_17DBA: .fullSST: */
	/* undo a few things, if the object couldn't load */
	if ((s8)r8(a0 + 2) < 0)         /* does the object get a respawn table entry? */
		w8(a5 + 1, r8(a5 + 1) + 1); /* since we didn't load the object, undo last change */
	a0 += 6;                        /* go back to last object */
/* loc_17DC6: */
done2:
	w32(a4 + 4, a0); /* remember current object from the left */
/* loc_17DCA: */
unloadObjects:
	a0 = r32(a4);          /* get next object from the right */
	SETW(d6, W(d6) + 3);   /* look two chunks beyond the right edge of the screen */

	/* .nextObject3:
	 * subtract number of objects that have been moved out of range (from the right side) */
	while (B(d6) == r8(a0 - 6)) { /* is the previous object's X pos less than d6? */
		if ((s8)r8(a0 - 4) < 0)   /* does the previous object get a respawn table entry? */
			w8(a5, r8(a5) - 1);   /* respawn index of next object to the left */
		a0 -= 6;
	}                             /* continue with previous object */
/* loc_17DE0: .done3: */
	w32(a4, a0); /* remember next object from the right */
}

/* loc_17DE4: */
static void ObjMan2P_GoingForward(void)
{
	bool carry;

	SETW(d6, W(d6) + 2); /* look forward two chunks */

	/* Slide the object block indices to the left, and insert the new object block at the right. */
	SETB(d2, r8(a1));
	w8(a1, r8(a1 + 1));
	w8(a1 + 1, r8(a1 + 2));
	w8(a1 + 2, B(d6));
	/* d2 now hold the index of the object block to be unloaded, which was pushed out of the right side. */

	/* Check if the other player has the to-be-unloaded object block loaded. */
	if (B(d2) == r8(a6) || B(d2) == r8(a6 + 1) || B(d2) == r8(a6 + 2)) {
		/* .blockNeededByOtherPlayer: */
		ObjectsManager_2P_FindEmptyObjectBlock();
	} else {
		/* If the other player does not have this object block loaded, then we're free to unload it. */
		ObjectsManager_2P_UnloadObjectBlock();
	}
/* loc_17E10: .haveEmptyObjectBlock: */
	if (ObjectsManager_2P_IsObjectBlockAlreadyLoaded()) {
		/* Block is already loaded: just update the pointer and respawn index without actually loading anything. */
		a0 = r32(a4);

		/* .nextObject1: */
		while (B(d6) == r8(a0)) {   /* is the object's X pos greater than d6? */
			if ((s8)r8(a0 + 2) < 0) /* does the object get a respawn table entry? */
				w8(a5, r8(a5) + 1); /* respawn index of next object to the right */
			a0 += 6;
		}                           /* continue with next object */
		/* loc_17E28: .done1: */
		w32(a4, a0); /* remember next object from the right */
		goto unloadObjects;
	}

/* loc_17E2C: .blockNotAlreadyLoaded: */
	a0 = r32(a4);
	w8(a1, B(d6));

	/* .nextObject2:
	 * load all objects right of the screen that are now in range */
	for (;;) {
		if (B(d6) != r8(a0))        /* is object's x position >= d6? */
			break;                  /* if yes, branch */
		if ((s8)r8(a0 + 2) < 0) {   /* does the object get a respawn table entry? */
			SETB(d2, r8(a5));       /* respawn index of this object */
			w8(a5, r8(a5) + 1);     /* respawn index of next object to the left */
		}
		if (!ChkLoadObj_2P())       /* load object (and get address of next object) */
			break;                  /* continue loading objects, if the SST isn't full */
	}
/* loc_17E44: .done2: */
	w32(a4, a0); /* remember current object from the right */
/* loc_17E46: */
unloadObjects:
	a0 = r32(a4 + 4);       /* get next object from the left */
	carry = W(d6) < 3;
	SETW(d6, W(d6) - 3);    /* look one chunk behind the left edge of the screen */
	if (!carry) {           /* branch, if camera position would be behind level's left boundary */
		/* loc_17E4E: .nextObject3:
		 * subtract number of objects that have been moved out of range (from the left) */
		while (B(d6) == r8(a0)) {   /* is object's x position >= d6? */
			if ((s8)r8(a0 + 2) < 0) /* does the object get a respawn table entry? */
				w8(a5 + 1, r8(a5 + 1) + 1); /* respawn index of next object to the right */
			a0 += 6;
		}                           /* continue with previous object */
	}
/* loc_17E60: .done3: */
	w32(a4 + 4, a0); /* remember current object from the left */
}

/* loc_17E66: ObjMan_2P_UnkSub1:
 * Returns true (the zero flag) if the block in d6 is already loaded. */
bool ObjectsManager_2P_IsObjectBlockAlreadyLoaded(void)
{
	/* Preserve 'a1'. */
	u32 saved_a1 = a1;
	bool loaded = true;

	/* 'Object_RAM_block_indices' is a list of blocks which are already loaded. */
	a1 = Object_RAM_block_indices;
	/* Check indices 1 to 6. */
	if (B(d6) == r8(a1++)) goto blockAlreadyLoaded;
	if (B(d6) == r8(a1++)) goto blockAlreadyLoaded;
	if (B(d6) == r8(a1++)) goto blockAlreadyLoaded;
	if (B(d6) == r8(a1++)) goto blockAlreadyLoaded;
	if (B(d6) == r8(a1++)) goto blockAlreadyLoaded;
	if (B(d6) == r8(a1++)) goto blockAlreadyLoaded;
	/* Make it so that a 'bne' instruction after the call to this function will branch. */
	d0 = 1;
	loaded = false;

blockAlreadyLoaded:
	/* Restore 'a1'. */
	a1 = saved_a1;
	return loaded;
}

/* loc_17E8A: ObjMan_2P_UnkSub2: */
void ObjectsManager_2P_FindEmptyObjectBlock(void)
{
	a1 = Object_RAM_block_indices;
	/* Check blocks 1 to 6. */
	a3 = Dynamic_Object_RAM_2P_End + (12 * 0) * object_size;
	if ((s8)r8(a1++) < 0) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 1) * object_size;
	if ((s8)r8(a1++) < 0) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 2) * object_size;
	if ((s8)r8(a1++) < 0) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 3) * object_size;
	if ((s8)r8(a1++) < 0) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 4) * object_size;
	if ((s8)r8(a1++) < 0) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 5) * object_size;
	if ((s8)r8(a1++) < 0) goto foundBlock;
	/* This code should never be reached. */

foundBlock:
	/* Rewind a little so that 'a1' points to the object block index that we found. */
	a1 -= 1;
}

/* this sub-routine appears to determine which 12-slot block of object RAM
 * corresponds to the current out-of-range camera positon (in d2) and deletes
 * the objects in this block. This most likely takes over the functionality
 * of markObjGone, as that routine isn't called in two player mode.
 * loc_17EC6: ObjectsManager_2P_UnkSub3: */
void ObjectsManager_2P_UnloadObjectBlock(void)
{
	/* Find which object block holds this object block index. */
	a1 = Object_RAM_block_indices;
	/* Check blocks 1 to 6. */
	a3 = Dynamic_Object_RAM_2P_End + (12 * 0) * object_size;
	if (B(d2) == r8(a1++)) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 1) * object_size;
	if (B(d2) == r8(a1++)) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 2) * object_size;
	if (B(d2) == r8(a1++)) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 3) * object_size;
	if (B(d2) == r8(a1++)) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 4) * object_size;
	if (B(d2) == r8(a1++)) goto foundBlock;
	a3 = Dynamic_Object_RAM_2P_End + (12 * 5) * object_size;
	if (B(d2) == r8(a1++)) goto foundBlock;
	/* This code should never be reached. */

foundBlock:
	/* Mark this object block as empty. */
	a1 -= 1;
	w8(a1, 0xFF);

	/* Delete all objects in this block. */
	{
		u32 saved_a1 = a1, saved_a3 = a3;
		d1 = 0;      /* used later to delete objects */
		d2 = 12 - 1; /* The number of objects per block */

		/* loc_17F0A: ObjMan2P_UnkSub3_DeleteBlockLoop: */
		do {
			if (r8(a3 + id) != 0) { /* branch if slot is empty */
				a1 = a3;
				d0 = 0;
				SETB(d0, r8(a1 + respawn_index)); /* does object remember its state? */
				if (B(d0) != 0) {                 /* if not, branch */
					u32 entry = a2 + 2 + EXT16(W(d0));
					w8(entry, r8(entry) & 0x7F);  /* else, clear entry in respawn table */
				}
				/* inlined DeleteObject2: */
				d0 = bytesToLcnt(next_object); /* we want to clear up to the next object */
				/* note: d1 is already 0 */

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
			/* loc_17F26: ObjMan2P_UnkSub3_DeleteBlock_SkipObj: */
			a3 += next_object;
		} while (dbf(&d2));

		d2 = 0;
		a1 = saved_a1;
		a3 = saved_a3;
	}
}

/* loc_17F80:
 * Returns the zero flag, like ChkLoadObj. */
static bool ChkLoadObj_2P(void)
{
	if ((s8)r8(a0 + 2) < 0) { /* does the object get a respawn table entry? */
		u32 entry = a2 + 2 + EXT16(W(d2));
		u8 value = r8(entry);
		w8(entry, value | 0x80); /* mark object as loaded */
		if (value & 0x80) {      /* branch if it wasn't already loaded */
			a0 += 6; /* next object */
			d0 = 0;  /* let the objects manager know that it can keep going */
			return true;
		}
	}

	if (r8(a0 + 2) & (1 << 4)) {
		/* if this branch isn't taken, then this object would
		 * not be loaded into one of the 12 byte blocks after
		 * Dynamic_Object_RAM_2P_End and would most likely end
		 * up somewhere before this in Dynamic_Object_RAM */
		if (!AllocateObject())
			return false;
	} else {
		if (!AllocateObject_2P()) /* find empty slot in current 12 object block */
			return false;         /* branch, if there is no room left in this block */
	}
/* loc_17FAA: ChkLoadObj_2P_LoadData: */
	w16(a1 + x_pos, r16(a0));
	a0 += 2;
	SETW(d0, r16(a0)); /* there are three things stored in this word */
	a0 += 2;
	if ((s16)W(d0) < 0) /* branch, if the object doesn't get a respawn table entry */
		w8(a1 + respawn_index, B(d2));
	SETW(d1, W(d0));           /* copy for later */
	SETW(d0, W(d0) & 0xFFF);   /* get y-position */
	w16(a1 + y_pos, W(d0));
	SETW(d1, W(d1) << (render_flags_y_flip + 2) | W(d1) >> (16 - (render_flags_y_flip + 2))); /* adjust bits */
	SETB(d1, B(d1) & (1 << render_flags_x_flip | 1 << render_flags_y_flip)); /* get render flags */
	w8(a1 + render_flags, B(d1));
	w8(a1 + status, B(d1));
	w8(a1 + id, r8(a0)); /* load obj */
	a0 += 1;
	w8(a1 + subtype, r8(a0));
	a0 += 1;
	d0 = 0;
	return true;
}
