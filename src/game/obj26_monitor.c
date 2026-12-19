/*
 * Object 26 - Monitor. The power-ups themselves are handled by the next
 * object (obj2e_monitor_contents.c); this just does the monitor collision
 * and graphics.
 * s2.asm: Obj26 (Sprite_12974) .. Obj26_Break / Obj26_SpawnSmoke,
 * SolidObject_Monitor, SolidObject_Monitor_Sonic, SolidObject_Monitor_Tails,
 * Obj26_ChkOverEdge.
 */
#include "s2.h"

/* FIX: monitor_respawn_index - a monitor spawned in Debug Mode has no respawn entry, but Obj26 uses entry 0 anyway, so later debug monitors spawn broken */

/* Sprite_12974: Obj_Monitor: */
void Obj26(void)
{
	u16 index;

	d0 = 0;
	SETB(d0, r8(a0 + routine));
	index = W(d0);
	SETW(d1, r16(Obj26_Index + EXT16(W(d0))));
	/* off_12982: Obj26_Index */
	switch (index) {
	case 0: Obj26_Init(); break;
	case 2: Obj26_Main(); break;
	case 4: Obj26_Break(); break;
	case 6: Obj26_Animate(); break;
	case 8: MarkObjGone(); break; /* BranchTo2_MarkObjGone */
	default: not_yet_fatal("Obj26: routine outside Obj26_Index");
	}
}

/* loc_1298C: obj_26_sub_0: Obj_26_Init: */
void Obj26_Init(void)
{
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + y_radius, 28 / 2);
	w8(a0 + x_radius, 28 / 2);
	w32(a0 + mappings, Obj26_MapUnc_12D36);
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Powerups, 0, 0));
	Adjust2PArtPointer();
	w8(a0 + render_flags, 1 << render_flags_level_fg);
	w8(a0 + priority, 3);
	w8(a0 + width_pixels, 30 / 2);

	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	/* If you spawn a monitor in Debug Mode and destroy it, then every
	 * monitor that is spawned with Debug Mode afterwards will be broken.
	 * The cause of the bug is that the spawned monitor does not have a
	 * respawn entry, but this object fails to check for that before
	 * accessing the respawn table.
	 * Knuckles in Sonic 2 contains this half of the bugfix, but not the
	 * other half under 'Obj26_SpawnSmoke'. */
	if (!fix.monitor_respawn_index || B(d0) != 0) {
		u32 entry = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(entry, r8(entry) & ~(1 << 7));
		if (r8(entry) & (1 << 0)) { /* if this bit is set it means the monitor is already broken */
			w8(a0 + routine, 8);    /* set monitor to 'broken' state */
			w8(a0 + mapping_frame, 0xB);
			return;
		}
	}
	w8(a0 + collision_flags, col_32x32 | col_item);
	w8(a0 + anim, r8(a0 + subtype)); /* subtype = icon to display */
	if (r16(Two_player_mode) != 0)   /* is it two player mode? */
		w8(a0 + anim, 9);            /* use '?' icon */
	Obj26_Main();
}

/* loc_12A00: obj_26_sub_2: */
void Obj26_Main(void)
{
	SETB(d0, r8(a0 + routine_secondary));
	if (B(d0) != 0) {
		/* only when secondary routine isn't 0
		 * make monitor fall */
		ObjectMoveAndFall();
		ObjCheckFloorDist();
		if ((s16)W(d1) < 0) {                          /* is monitor in the ground? */
			w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* move monitor out of the ground */
			w16(a0 + y_vel, 0);
			w8(a0 + routine_secondary, 0);            /* stop monitor from falling */
		}
	}
	SolidObject_Monitor();
}

/* loc_1271C: */
void SolidObject_Monitor(void)
{
	SETW(d1, 0x1A); /* monitor's width */
	SETW(d2, 0xF);
	SETW(d3, W(d2));
	SETW(d3, W(d3) + 1);
	SETW(d4, r16(a0 + x_pos));
	a1 = MainCharacter; /* a1=character */
	d6 = p1_standing_bit;
	{
		u32 s1 = d1, s2 = d2, s3 = d3, s4 = d4;
		SolidObject_Monitor_Sonic();
		d1 = s1; d2 = s2; d3 = s3; d4 = s4;
	}
	a1 = Sidekick; /* a1=character */
	d6 = p2_standing_bit;
	SolidObject_Monitor_Tails();
	Obj26_Animate();
}

/* loc_12A4E: */
void Obj26_Animate(void)
{
	a1 = Ani_obj26;
	AnimateSprite();
	/* BranchTo2_MarkObjGone */
	MarkObjGone();
}

/* sub_12756: */
void SolidObject_Monitor_Sonic(void)
{
	if (r8(a0 + status) & (1 << (d6 & 7))) { /* is Sonic standing on the monitor? */
		Obj26_ChkOverEdge();                 /* if yes, branch */
		return;
	}
	if (r8(a1 + anim) != AniIDSonAni_Roll) { /* is Sonic spinning? */
		SolidObject_cont();                  /* if not, branch */
		return;
	}
}

/* sub_12768: */
void SolidObject_Monitor_Tails(void)
{
	if (r8(a0 + status) & (1 << (d6 & 7))) { /* is Tails standing on the monitor? */
		Obj26_ChkOverEdge();                 /* if yes, branch */
		return;
	}
	if (r16(Two_player_mode) == 0) {         /* is it two player mode? */
		SolidObject_cont();                  /* if not, branch */
		return;
	}
	/* in one player mode monitors always behave as solid for Tails */
	if (r8(a1 + anim) != AniIDSonAni_Roll) { /* is Tails spinning? */
		SolidObject_cont();                  /* if not, branch */
		return;
	}
}

/* loc_12782: Checks if the player has walked over the edge of the monitor. */
void Obj26_ChkOverEdge(void)
{
	SETW(d2, W(d1));
	SETW(d2, W(d2) + W(d2));
	if (!(r8(a1 + status) & (1 << status_player_in_air))) { /* is the character in the air? */
		/* check, if character is standing on */
		SETW(d0, r16(a1 + x_pos));
		SETW(d0, W(d0) - r16(a0 + x_pos));
		SETW(d0, W(d0) + W(d1));
		if ((s16)W(d0) >= 0) { /* branch, if character is behind the left edge of the monitor */
			if (W(d0) < W(d2)) {
				/* branch, if character is not beyond the right edge of the monitor */
				/* loc_127B2: Obj26_CharStandOn: */
				SETW(d2, W(d4));
				MvSonicOnPtfm();
				d4 = 0;
				return;
			}
		}
	}
	/* if the character isn't standing on the monitor */
	w8(a1 + status, r8(a1 + status) & ~(1 << status_player_on_object)); /* clear 'on object' bit */
	w8(a1 + status, r8(a1 + status) | 1 << status_player_in_air);       /* set 'in air' bit */
	w8(a0 + status, r8(a0 + status) & ~(1 << (d6 & 7)));               /* clear 'standing on' bit for the current character */
	d4 = 0;
}

/* loc_12AC2: obj_26_sub_4: */
void Obj26_Break(void)
{
	SETB(d0, r8(a0 + status));
	SETB(d0, B(d0) & (standing_mask | pushing_mask)); /* is someone touching the monitor? */
	if (B(d0) != 0) {
		SETB(d1, B(d0));
		SETB(d1, B(d1) & (p1_standing | p1_pushing)); /* is it the main character? */
		if (B(d1) != 0) {
			w8(MainCharacter + status, r8(MainCharacter + status) & (u8)~(1 << status_player_on_object | 1 << status_player_pushing));
			w8(MainCharacter + status, r8(MainCharacter + status) | 1 << status_player_in_air); /* prevent Sonic from walking in the air */
		}
		SETB(d0, B(d0) & (p2_standing | p2_pushing)); /* is it the sidekick? */
		if (B(d0) != 0) {
			w8(Sidekick + status, r8(Sidekick + status) & (u8)~(1 << status_player_on_object | 1 << status_player_pushing));
			w8(Sidekick + status, r8(Sidekick + status) | 1 << status_player_in_air); /* prevent Tails from walking in the air */
		}
	}

	/* loc_127EC: Obj26_SpawnIcon: */
	w8(a0 + status, 0);
	w8(a0 + routine, r8(a0 + routine) + 2);
	w8(a0 + collision_flags, col_none);
	if (AllocateObject()) {
		w8(a1 + id, ObjID_MonitorContents);      /* load obj2E */
		w16(a1 + x_pos, r16(a0 + x_pos));        /* set icon's position */
		w16(a1 + y_pos, r16(a0 + y_pos));
		w8(a1 + anim, r8(a0 + anim));
		w16(a1 + parent, r16(a0 + parent));      /* parent gets the item */
	}

	/* loc_1281E: Obj26_SpawnSmoke: */
	if (AllocateObject()) {
		w8(a1 + id, ObjID_Explosion); /* load obj27 */
		w8(a1 + routine, r8(a1 + routine) + 2);
		w16(a1 + x_pos, r16(a0 + x_pos));
		w16(a1 + y_pos, r16(a0 + y_pos));
	}
	a2 = Object_Respawn_Table;
	d0 = 0;
	SETB(d0, r8(a0 + respawn_index));
	/* If you spawn a monitor in Debug Mode and destroy it, then every
	 * monitor that is spawned with Debug Mode afterwards will be broken.
	 * The cause of the bug is that the spawned monitor does not have a
	 * respawn entry, but this object fails to check for that before
	 * accessing the respawn table. */
	if (!fix.monitor_respawn_index || B(d0) != 0) {
		u32 entry = a2 + (Obj_respawn_data - Object_Respawn_Table) + EXT16(W(d0));
		w8(entry, r8(entry) | 1 << 0); /* mark monitor as destroyed */
	}
	w8(a0 + anim, 0xA);
	DisplaySprite();
}
