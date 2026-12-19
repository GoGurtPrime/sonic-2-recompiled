/*
 * Object 56 - EHZ boss (the bottom part of the vehicle with the ability to
 * fly is the parent object). s2.asm: Obj56 (Sprite_2EF18) .. loc_2F8DA
 * (Obj56_VehicleTop), with loc_2F098, loc_2F484, loc_2F4A6, loc_2F8AA.
 *
 * #status.npc.no_balancing,status(ax) set via collision response routine
 * (Touch_Enemy_Part2) when after a hit collision_property(ax) = hitcount has
 * reached zero
 * objoff_2A(ax)	used as timer (countdown)
 * objoff_2C(ax)	tertiary rountine counter
 * #0,objoff_2D(ax)	set when Robotnik is on ground
 * #1,objoff_2D(ax)	set when Robotnik is active (moving back & forth)
 * #2,objoff_2D(ax)	set when Robotnik is flying off after being defeated
 * #3,objoff_2D(ax)	flag to separate spike from vehicle
 * objoff_2E(ax)	y_position of wheels
 * objoff_34(ax)	parent object
 * objoff_3C(ax)	timer after defeat
 */
#include "s2.h"

#define BSET8(addr, bit) w8((addr), r8(addr) | (u8)(1 << (bit)))
#define BCLR8(addr, bit) w8((addr), r8(addr) & (u8)~(1 << (bit)))
#define BCHG8(addr, bit) w8((addr), r8(addr) ^ (u8)(1 << (bit)))
#define BTST8(addr, bit) ((r8(addr) >> (bit)) & 1)

void Obj56_Init(void);
void loc_2F098(void);
void loc_2F262(void);
void loc_2F27C(void);
void loc_2F2A8(void);
void loc_2F2BA(void);
void loc_2F2E0(void);
void loc_2F304(void);
void loc_2F336(void);
void loc_2F374(void);
void loc_2F38A(void);
void loc_2F3A2(void);
void loc_2F424(void);
bool loc_2F442(void);
void loc_2F484(void);
void loc_2F4A6(void);
void loc_2F4EE(void);
void loc_2F52A(void);
void loc_2F54E(void);
void loc_2F560(void);
void loc_2F5C6(void);
void loc_2F5F6(void);
void loc_2F664(void);
void loc_2F67C(void);
void loc_2F714(void);
void loc_2F746(void);
void loc_2F7A6(void);
void loc_2F7D2(void);
void loc_2F7F4(void);
void loc_2F824(void);
void loc_2F8AA(void);
void loc_2F8DA(void);

/* Sprite_2EF18: */
void Obj56(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(Obj56_Index + EXT16(W(d0))));
	/* off_2EF26: */
	switch (W(d0)) {
	case 0x0: Obj56_Init(); break; /* 0 - Init */
	case 0x2: loc_2F262(); break;  /* 2 - Flying vehicle, bottom = main object */
	case 0x4: loc_2F54E(); break;  /* 4 - Propeller normal */
	case 0x6: loc_2F5F6(); break;  /* 6 - Vehicle on ground */
	case 0x8: loc_2F664(); break;  /* 8 - Wheels */
	case 0xA: loc_2F7F4(); break;  /* A - Spike */
	case 0xC: loc_2F52A(); break;  /* C - Propeller after defeat */
	case 0xE: loc_2F8DA(); break;  /* E - Flying vehicle, top */
	default:  not_yet_fatal("Obj56: routine outside Obj56_Index");
	}
}

/* loc_2EF36: */
void Obj56_Init(void)
{
	w32(a0 + mappings, Obj56_MapUnc_2FAF8); /* main object */
	w16(a0 + art_tile, make_art_tile(ArtTile_ArtNem_Eggpod_1, 1, 0)); /* vehicle with ability to fly, bottom part */
	w8(a0 + render_flags, r8(a0 + render_flags) | 1 << render_flags_level_fg);
	w8(a0 + subtype, 0x81);
	w16(a0 + x_pos, 0x29D0);
	w16(a0 + y_pos, 0x426);
	w8(a0 + width_pixels, 64 / 2);
	w8(a0 + y_radius, 40 / 2);
	w8(a0 + priority, 4);
	w8(a0 + collision_flags, col_48x48);
	w8(a0 + collision_property, 8); /* hitcount */
	w8(a0 + routine, r8(a0 + routine) + 2);
	w16(a0 + objoff_30, r16(a0 + x_pos));
	w16(a0 + objoff_38, r16(a0 + y_pos));
	Adjust2PArtPointer();
	if (AllocateObjectAfterCurrent()) { /* vehicle with ability to fly, top part */
		w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
		w32(a1 + objoff_34, a0); /* link top and bottom to each other */
		w32(a0 + objoff_34, a1); /* i.e. addresses for cross references */
		w32(a1 + mappings, Obj56_MapUnc_2FAF8);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_Eggpod_1, 0, 0));
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 64 / 2);
		w8(a1 + priority, 4);
		w32(a1 + x_pos, r32(a0 + x_pos));
		w32(a1 + y_pos, r32(a0 + y_pos));
		w8(a1 + routine, 0xE);
		w8(a1 + anim, 1); /* normal animation */
		w8(a1 + render_flags, r8(a0 + render_flags));
	}
	if (AllocateObjectAfterCurrent()) { /* Vehicle on ground */
		w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
		w32(a1 + objoff_34, a0); /* linked to main object */
		w32(a1 + mappings, Obj56_MapUnc_2FA58);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EHZBoss, 0, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 96 / 2);
		w8(a1 + y_radius, 32 / 2);
		w8(a1 + priority, 3);
		w16(a1 + x_pos, 0x2AF0);
		w32(a1 + y_pos, r32(a0 + y_pos));
		w8(a1 + routine, 6);
	}
	loc_2F098();
	w16(a0 + objoff_38, r16(a0 + objoff_38) - 8);
	w16(a0 + x_pos, 0x2AF0);
	w16(a0 + y_pos, 0x2F8);
	if (!AllocateObjectAfterCurrent()) /* propeller normal */
		return;
	w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
	w32(a1 + objoff_34, a0); /* linked to main object */
	w32(a1 + mappings, Obj56_MapUnc_2F970);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EggChoppers, 1, 0));
	Adjust2PArtPointer2();
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 0x40);
	w8(a1 + priority, 3);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w16(a1 + objoff_2A, 0x1E);
	w8(a1 + routine, 4);
}

void loc_2F098(void)
{
	if (AllocateObjectAfterCurrent()) { /* first foreground wheel */
		w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
		w32(a1 + objoff_34, a0); /* linked to main object */
		w32(a1 + mappings, Obj56_MapUnc_2FA58);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EHZBoss, 1, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + priority, 2);
		w8(a1 + y_radius, 32 / 2);
		w8(a1 + x_radius, 32 / 2);
		w16(a1 + x_pos, 0x2AF0);
		w32(a1 + y_pos, r32(a0 + y_pos));
		w16(a1 + x_pos, r16(a1 + x_pos) + 0x1C);
		w16(a1 + y_pos, r16(a1 + y_pos) + 0xC);
		w8(a1 + routine, 8);
		w8(a1 + mapping_frame, 4);
		w8(a1 + anim, 1);
		w16(a1 + objoff_2A, 0xA);
		w8(a1 + subtype, 0);
	}
	if (AllocateObjectAfterCurrent()) { /* second foreground wheel */
		w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
		w32(a1 + objoff_34, a0); /* linked to main object */
		w32(a1 + mappings, Obj56_MapUnc_2FA58);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EHZBoss, 1, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + priority, 2);
		w8(a1 + y_radius, 32 / 2);
		w8(a1 + x_radius, 32 / 2);
		w16(a1 + x_pos, 0x2AF0);
		w32(a1 + y_pos, r32(a0 + y_pos));
		w16(a1 + x_pos, r16(a1 + x_pos) + (u16)-0xC);
		w16(a1 + y_pos, r16(a1 + y_pos) + 0xC);
		w8(a1 + routine, 8);
		w8(a1 + mapping_frame, 4);
		w8(a1 + anim, 1);
		w16(a1 + objoff_2A, 0xA);
		w8(a1 + subtype, 1);
	}
	if (AllocateObjectAfterCurrent()) { /* background wheel */
		w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
		w32(a1 + objoff_34, a0); /* linked to main object */
		w32(a1 + mappings, Obj56_MapUnc_2FA58);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EHZBoss, 1, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 32 / 2);
		w8(a1 + priority, 3);
		w8(a1 + y_radius, 32 / 2);
		w8(a1 + x_radius, 32 / 2);
		w16(a1 + x_pos, 0x2AF0);
		w32(a1 + y_pos, r32(a0 + y_pos));
		w16(a1 + x_pos, r16(a1 + x_pos) + (u16)-0x2C);
		w16(a1 + y_pos, r16(a1 + y_pos) + 0xC);
		w8(a1 + routine, 8);
		w8(a1 + mapping_frame, 6);
		w8(a1 + anim, 2);
		w16(a1 + objoff_2A, 0xA);
		w8(a1 + subtype, 2);
	}
	if (AllocateObjectAfterCurrent()) { /* Spike */
		w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
		w32(a1 + objoff_34, a0); /* linked to main object */
		w32(a1 + mappings, Obj56_MapUnc_2FA58);
		w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EHZBoss, 1, 0));
		Adjust2PArtPointer2();
		w8(a1 + render_flags, 1 << render_flags_level_fg);
		w8(a1 + width_pixels, 64 / 2);
		w8(a1 + priority, 2);
		w16(a1 + x_pos, 0x2AF0);
		w32(a1 + y_pos, r32(a0 + y_pos));
		w16(a1 + x_pos, r16(a1 + x_pos) + (u16)-0x36);
		w16(a1 + y_pos, r16(a1 + y_pos) + 8);
		w8(a1 + routine, 0xA);
		w8(a1 + mapping_frame, 1);
		w8(a1 + anim, 0);
	}
}

/* Obj56_VehicleMain: */
void loc_2F262(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_2F270 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_2F27C(); break; /* 0 - approaching diagonally */
	case 0x2: loc_2F2A8(); break; /* 2 - final approaching stage (vertically/waiting) */
	case 0x4: loc_2F304(); break; /* 4 - moving back and forth */
	case 0x6: loc_2F336(); break; /* 6 - boss defeated, falling/lying on ground */
	case 0x8: loc_2F374(); break; /* 8 - boss idle for $C frames */
	case 0xA: loc_2F38A(); break; /* A - flying off, moving camera */
	default:  not_yet_fatal("Obj56: routine_secondary outside off_2F270");
	}
}

/* Obj56_VehicleMain_Sub0: */
void loc_2F27C(void)
{
	w8(a0 + collision_flags, col_none);
	if ((s16)r16(a0 + x_pos) <= 0x29D0) /* reached the point to unite with bottom vehicle? */
		goto loc_2F29A;
	w16(a0 + x_pos, r16(a0 + x_pos) - 1);
	w16(a0 + y_pos, r16(a0 + y_pos) + 1); /* move diagonally down */
	DisplaySprite();
	return;

loc_2F29A:
	w16(a0 + x_pos, 0x29D0);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* next routine */
	DisplaySprite();
}

/* Obj56_VehicleMain_Sub2: */
void loc_2F2A8(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2C)); /* tertiary routine */
	SETW(d1, r16(off_2F2B6 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_2F2BA(); break; /* 0 - moving down to ground vehicle vertically */
	case 0x2: loc_2F2E0(); break; /* 2 - not moving, delay until activation */
	default:  not_yet_fatal("Obj56: objoff_2C outside off_2F2B6");
	}
}

/* Obj56_VehicleMain_Sub2_0: */
void loc_2F2BA(void)
{
	if ((s16)r16(a0 + y_pos) >= 0x41E)
		goto loc_2F2CC;
	w16(a0 + y_pos, r16(a0 + y_pos) + 1); /* move vertically (down) */
	DisplaySprite();
	return;

loc_2F2CC:
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) + 2); /* tertiary routine */
	BSET8(a0 + objoff_2D, 0); /* Robotnik on ground (relevant for propeller) */
	w16(a0 + objoff_2A, 60); /* timer for standing still */
	DisplaySprite();
}

/* Obj56_VehicleMain_Sub2_2: */
void loc_2F2E0(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* timer */
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		DisplaySprite();
		return;
	}
	w16(a0 + x_vel, (u16)-0x200);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + collision_flags, col_48x48);
	BSET8(a0 + objoff_2D, 1); /* boss now active and moving */
	DisplaySprite();
}

/* Obj56_VehicleMain_Sub4: */
void loc_2F304(void)
{
	loc_2F4A6(); /* routine to handle hits */
	loc_2F484(); /* position check, sets direction */
	SETW(d0, r16(a0 + objoff_2E)); /* y_position of wheels */
	SETW(d0, W(d0) >> 1);
	SETW(d0, W(d0) - 0x14);
	w16(a0 + y_pos, W(d0)); /* set y_pos depending on wheels */
	w16(a0 + objoff_2E, 0);
	d2 = r32(a0 + x_pos);
	SETW(d0, r16(a0 + x_vel));
	d0 = EXT16(W(d0));
	d0 <<= 8;
	d2 += d0;
	w32(a0 + x_pos, d2); /* set x_pos depening on velocity */
	DisplaySprite();
}

/* Obj56_VehicleMain_Sub6: */
void loc_2F336(void)
{
	w16(a0 + objoff_3C, r16(a0 + objoff_3C) - 1); /* timer set after defeat */
	if ((s16)r16(a0 + objoff_3C) < 0) /* if countdown finished */
		goto loc_2F35C;
	Boss_LoadExplosion();
	ObjectMoveAndFall();
	ObjCheckFloorDist();
	if ((s16)W(d1) >= 0) {
		DisplaySprite();
		return;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + W(d1));
	w16(a0 + y_vel, 0); /* set to ground and stand still */
	DisplaySprite();
	return;

loc_2F35C:
	w16(a0 + x_vel, 0);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_3C, (u16)-0x26);
	w16(a0 + objoff_2A, 0xC);
	DisplaySprite();
}

/* Obj56_VehicleMain_Sub8: */
void loc_2F374(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* timer */
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		DisplaySprite();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_2C, 0); /* tertiary routine */
	DisplaySprite();
}

/* Obj56_VehicleMain_SubA: */
void loc_2F38A(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2C)); /* tertiary routine */
	SETW(d1, r16(off_2F39C + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_2F3A2(); break; /* 0 - initialize propellor */
	case 0x2: loc_2F424(); break; /* 2 - waiting */
	case 0x4:                     /* 4 - flying off */
		if (loc_2F442())
			return; /* addq.w #4,sp: deleted, skip the DisplaySprite */
		break;
	default:  not_yet_fatal("Obj56: objoff_2C outside off_2F39C");
	}
	DisplaySprite();
}

/* Obj56_VehicleMain_SubA_0: */
void loc_2F3A2(void)
{
	BCLR8(a0 + objoff_2D, 0); /* Robotnik off ground */
	if (!AllocateObjectAfterCurrent()) /* reload propeller after defeat */
		return;
	w8(a1 + id, ObjID_EHZBoss); /* load obj56 */
	w32(a1 + objoff_34, a0); /* linked to main object */
	w32(a1 + mappings, Obj56_MapUnc_2F970);
	w16(a1 + art_tile, make_art_tile(ArtTile_ArtNem_EggChoppers, 1, 0));
	Adjust2PArtPointer2();
	w8(a1 + render_flags, 1 << render_flags_level_fg);
	w8(a1 + width_pixels, 64 / 2);
	w8(a1 + priority, 3);
	w32(a1 + x_pos, r32(a0 + x_pos));
	w32(a1 + y_pos, r32(a0 + y_pos));
	w16(a1 + y_pos, r16(a1 + y_pos) + 0xC);
	w8(a1 + status, r8(a0 + status));
	w8(a1 + render_flags, r8(a0 + render_flags));
	w8(a1 + routine, 0xC);
	w8(a1 + anim, 2);
	w16(a1 + objoff_2A, 0x10); /* timer */
	w16(a0 + objoff_2A, 0x32); /* timer */
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) + 2); /* tertiary routine - increase */
	PlayLevelMusic(); /* play level Music */
	w8(Boss_defeated_flag, 1);
}

/* Obj56_VehicleMain_SubA_2: */
void loc_2F424(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* timer */
	if ((s16)r16(a0 + objoff_2A) >= 0)
		return;
	BSET8(a0 + objoff_2D, 2); /* Robotnik flying off */
	w16(a0 + objoff_2A, 0x60); /* timer */
	w8(a0 + objoff_2C, r8(a0 + objoff_2C) + 2); /* tertiary routine */
	LoadPLC_AnimalExplosion(); /* PLC_Explosion */
}

/* Obj56_VehicleMain_SubA_4: returns true when it popped its caller's
 * return address (addq.w #4,sp). */
bool loc_2F442(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* timer */
	if ((s16)r16(a0 + objoff_2A) >= 0)
		goto loc_2F45C;
	BSET8(a0 + status, status_npc_x_flip);
	BSET8(a0 + render_flags, render_flags_x_flip);
	w16(a0 + x_pos, r16(a0 + x_pos) + 6);
	goto loc_2F460;

loc_2F45C:
	w16(a0 + y_pos, r16(a0 + y_pos) - 1);

loc_2F460:
	if (r16(Camera_Max_X_pos) >= 0x2AB0)
		goto loc_2F46E;
	w16(Camera_Max_X_pos, r16(Camera_Max_X_pos) + 2);
	return false;

loc_2F46E:
	if (BTST8(a0 + render_flags, render_flags_on_screen))
		return false;
	/* addq.w #4,sp */
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	DeleteObject2();
	DeleteObject();
	return true;
}

/* shared routine, checks positions and sets direction */
void loc_2F484(void)
{
	SETW(d0, r16(a0 + x_pos));
	if ((s16)W(d0) <= 0x28A0) /* beyond left boundary? */
		goto loc_2F494;
	if ((s16)W(d0) < 0x2B08) /* beyond right boundary? */
		return;

loc_2F494: /* beyond boundary */
	BCHG8(a0 + status, status_npc_x_flip); /* change direction */
	BCHG8(a0 + render_flags, render_flags_x_flip); /* mirror sprite */
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel)); /* change direction of velocity */
}

/* routine to handle hits */
void loc_2F4A6(void)
{
	if (r8(a0 + routine_secondary) >= 6) /* is only called when value is 4? */
		return; /* thus unnecessary? (return if greater or equal than 6) */
	if (BTST8(a0 + status, status_npc_no_balancing)) {
		loc_2F4EE(); /* Sonic has just defeated the boss (i.e. bit 7 set) */
		return;
	}
	if (r8(a0 + collision_flags) != 0) /* set to 0 when boss was hit by Touch_Enemy_Part2 */
		return; /* not 0, i.e. boss not hit */
	if (r8(a0 + objoff_3E) == 0) { /* boss already invincibile? */
		w8(a0 + objoff_3E, 0x20); /* boss invincibility timer */
		SETW(d0, SndID_BossHit);
		PlaySound(); /* play boss hit sound */
	}
	/* loc_2F4D0: */
	a1 = Normal_palette_line2 + 2;
	d0 = 0; /* black */
	if (r16(a1) == 0) /* already not black (i.e. white)? */
		SETW(d0, 0xEEE); /* white */
	/* loc_2F4DE: */
	w16(a1, W(d0)); /* set respective color */
	w8(a0 + objoff_3E, r8(a0 + objoff_3E) - 1); /* decrease boss invincibility timer */
	if (r8(a0 + objoff_3E) != 0)
		return;
	w8(a0 + collision_flags, col_48x48); /* if invincibility ended, allow collision again */
}

/* boss defeated */
void loc_2F4EE(void)
{
	d0 = 100;
	AddPoints(); /* add 1000 points, reward for defeating boss */
	w8(a0 + routine_secondary, 6);
	w16(a0 + x_vel, 0);
	w16(a0 + y_vel, (u16)-0x180);
	w16(a0 + objoff_3C, 0xB3); /* timer */
	BSET8(a0 + objoff_2D, 3); /* flag to separate spike from vehicle */
	a1 = r32(a0 + objoff_34); /* address top part */
	w8(a1 + anim, 4); /* flying off animation */
	w8(a1 + mapping_frame, 6);
	d0 = PLCID_Capsule;
	LoadPLC(); /* load egg prison */
}

/* Obj56_PropellerReloaded: Propeller after defeat */
void loc_2F52A(void)
{
	w16(a0 + y_pos, r16(a0 + y_pos) - 1); /* move up */
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* decrease timer */
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		DisplaySprite();
		return;
	}
	w8(a0 + routine, 4); /* Propeller normal */
	a1 = Ani_obj56_a;
	AnimateSprite();
	DisplaySprite();
}

/* Obj56_Propeller: Propeller normal */
void loc_2F54E(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_2F55C + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_2F560(); break; /* 0 - Robotnik in air */
	case 0x2: loc_2F5C6(); break; /* 2 - Robotnik on ground */
	default:  not_yet_fatal("Obj56: routine_secondary outside off_2F55C");
	}
}

/* Obj56_Propeller_Sub0 */
void loc_2F560(void)
{
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	if (r8(a1 + id) != ObjID_EHZBoss) {
		DeleteObject(); /* if boss non-existant */
		return;
	}
	if (!BTST8(a1 + objoff_2D, 0)) /* is Robotnik on ground? */
		goto loc_2F58E; /* if not, branch */
	w8(a0 + anim, 1);
	w16(a0 + objoff_2A, 0x18); /* timer until deletion */
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	SETB(d0, MusID_StopSFX);
	PlaySound();
	goto loc_2F5A0;

loc_2F58E: /* not on ground */
	SETB(d0, r8(Vint_runcount + 3));
	SETB(d0, B(d0) & 0x1F);
	if (B(d0) != 0)
		goto loc_2F5A0;
	SETB(d0, SndID_Helicopter);
	PlaySound();

loc_2F5A0:
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + status, r8(a1 + status));
	w8(a0 + render_flags, r8(a1 + render_flags));
	a1 = Ani_obj56_a;
	AnimateSprite();
	DisplaySprite();
}

/* Obj56_Propeller_Sub2 */
void loc_2F5C6(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* timer */
	if ((s16)r16(a0 + objoff_2A) >= 0)
		goto loc_2F5E8;
	if ((s16)r16(a0 + objoff_2A) <= -0x10) {
		DeleteObject();
		return;
	}
	w8(a0 + priority, 4);
	w16(a0 + y_pos, r16(a0 + y_pos) + 1); /* move down */
	DisplaySprite();
	return;

loc_2F5E8:
	a1 = Ani_obj56_a;
	AnimateSprite();
	DisplaySprite();
}

/* Obj56_GroundVehicle: */
void loc_2F5F6(void)
{
	if (r8(a0 + routine_secondary) != 0)
		goto loc_2F626;
	/* Obj56_GroundVehicle_Sub0: */
	if (r16(Camera_Min_X_pos) < 0x28F0) {
		DisplaySprite();
		return;
	}
	if ((s16)r16(a0 + x_pos) <= 0x29D0)
		goto loc_2F618;
	w16(a0 + x_pos, r16(a0 + x_pos) - 1);
	DisplaySprite();
	return;

loc_2F618:
	w16(a0 + x_pos, 0x29D0);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	DisplaySprite();
	return;

loc_2F626: /* Obj56_GroundVehicle_Sub2: */
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	if (!BTST8(a1 + objoff_2D, 1)) {
		DisplaySprite(); /* boss not moving yet (inactive) */
		return;
	}
	if (BTST8(a1 + objoff_2D, 2)) { /* Robotnik flying off flag */
		DisplaySprite();
		return;
	}
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w16(a0 + y_pos, r16(a0 + y_pos) + 8);
	w8(a0 + status, r8(a1 + status));
	if ((s8)r8(a0 + status) < 0) {
		DisplaySprite();
		return;
	}
	w8(a0 + render_flags, r8(a1 + render_flags));
	DisplaySprite();
}

/* Obj56_Wheel: */
void loc_2F664(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(off_2F672 + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x0: loc_2F67C(); break; /* 0 - wheels moving towards start position */
	case 0x2: loc_2F714(); break; /* 2 - standing still (boss inactive) */
	case 0x4: loc_2F746(); break; /* 4 - normal mode (boss active) */
	case 0x6: loc_2F7A6(); break; /* 6 - inactive while defeat */
	case 0x8: loc_2F7D2(); break; /* 8 - wheels bouncing away after defeat */
	default:  not_yet_fatal("Obj56: routine_secondary outside off_2F672");
	}
}

/* Obj56_Wheel_Sub0: */
void loc_2F67C(void)
{
	if (r16(Camera_Min_X_pos) < 0x28F0) {
		DisplaySprite();
		return;
	}
	w16(a0 + y_vel, 0x100);
	if ((s8)r8(a0 + subtype) > 1) /* wheel number (0-2) */
		goto loc_2F6B6; /* background wheel */
	if (r8(a0 + subtype) == 1)
		goto loc_2F6A6; /* second foreground wheel */
	/* first foreground wheel */
	if ((s16)r16(a0 + x_pos) <= 0x29EC)
		goto loc_2F6C6;
	w16(a0 + x_pos, r16(a0 + x_pos) - 1);
	goto loc_2F6E8;

loc_2F6A6: /* second foreground wheel */
	if ((s16)r16(a0 + x_pos) <= 0x29C4)
		goto loc_2F6D2;
	w16(a0 + x_pos, r16(a0 + x_pos) - 1);
	goto loc_2F6E8;

loc_2F6B6: /* background wheel */
	if ((s16)r16(a0 + x_pos) <= 0x29A4)
		goto loc_2F6DE;
	w16(a0 + x_pos, r16(a0 + x_pos) - 1);
	goto loc_2F6E8;

loc_2F6C6: /* first foreground wheel */
	w16(a0 + x_pos, 0x29EC);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	goto loc_2F6E8;

loc_2F6D2: /* second foreground wheel */
	w16(a0 + x_pos, 0x29C4);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	goto loc_2F6E8;

loc_2F6DE: /* background wheel */
	w16(a0 + x_pos, 0x29A4);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);

loc_2F6E8: /* routine for all wheels */
	ObjectMoveAndFall();
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0)
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* reset on floor */
	/* loc_2F6FA: */
	if (r8(a0 + routine_secondary) != 0)
		w16(a0 + x_vel, (u16)-0x200); /* if reached position, set velocity */
	/* loc_2F706: */
	a1 = Ani_obj56_b;
	AnimateSprite();
	DisplaySprite();
}

/* Obj56_Wheel_Sub2: */
void loc_2F714(void)
{
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	if (r8(a1 + id) != ObjID_EHZBoss) {
		DeleteObject(); /* if boss non-existant */
		return;
	}
	if (!BTST8(a1 + objoff_2D, 1)) {
		DisplaySprite(); /* boss not moving yet (inactive) */
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	if (r8(a0 + priority) != 2)
		goto BranchTo_JmpTo35_DisplaySprite;
	SETW(d0, r16(a0 + y_pos));
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	w16(a1 + objoff_2E, r16(a1 + objoff_2E) + W(d0));

BranchTo_JmpTo35_DisplaySprite:
	DisplaySprite();
}

/* Obj56_Wheel_Sub4: */
void loc_2F746(void)
{
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	if (r8(a1 + id) != ObjID_EHZBoss) {
		DeleteObject(); /* if boss non-existant */
		return;
	}
	w8(a0 + status, r8(a1 + status));
	w8(a0 + render_flags, r8(a1 + render_flags));
	if (BTST8(a0 + status, status_npc_no_balancing)) /* has Sonic just defeated the boss (i.e. bit 7 set)? */
		w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* if yes, Sub6 */
	/* loc_2F768: */
	loc_2F484(); /* position check, sets direction */
	ObjectMoveAndFall();
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0)
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* reset on floor */
	/* loc_2F77E: */
	w16(a0 + y_vel, 0x100);
	if (r8(a0 + priority) == 2) {
		SETW(d0, r16(a0 + y_pos));
		a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
		w16(a1 + objoff_2E, r16(a1 + objoff_2E) + W(d0));
	}
	/* loc_2F798: */
	a1 = Ani_obj56_b;
	AnimateSprite();
	DisplaySprite();
}

/* Obj56_Wheel_Sub6: */
void loc_2F7A6(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* timer, initially set to $A (first delay until wheels rolling off) */
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		DisplaySprite();
		return;
	}
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2); /* Sub8 */
	w16(a0 + objoff_2A, 0xA);
	w16(a0 + y_vel, (u16)-0x300); /* first bounce higher */
	if (r8(a0 + priority) == 2) {
		DisplaySprite();
		return;
	}
	w16(a0 + x_vel, (u16)-r16(a0 + x_vel)); /* into other direction */
	DisplaySprite();
}

/* Obj56_Wheel_Sub8: */
void loc_2F7D2(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1); /* timer, initially set to $A (second delay until wheels rolling off) */
	if ((s16)r16(a0 + objoff_2A) >= 0) {
		DisplaySprite();
		return;
	}
	ObjectMoveAndFall();
	ObjCheckFloorDist();
	if ((s16)W(d1) < 0) {
		w16(a0 + y_vel, (u16)-0x200); /* negative velocity to have bouncing effect */
		w16(a0 + y_pos, r16(a0 + y_pos) + W(d1)); /* reset on floor */
	}
	/* BranchTo_JmpTo36_MarkObjGone: */
	MarkObjGone();
}

/* Obj56_Spike: */
void loc_2F7F4(void)
{
	if (r8(a0 + routine_secondary) != 0) {
		loc_2F824();
		return;
	}
	/* Obj56_Spike_Sub0: */
	if (r16(Camera_Min_X_pos) < 0x28F0) {
		DisplaySprite();
		return;
	}
	if ((s16)r16(a0 + x_pos) <= 0x299A)
		goto loc_2F816;
	w16(a0 + x_pos, r16(a0 + x_pos) - 1);
	DisplaySprite();
	return;

loc_2F816:
	w16(a0 + x_pos, 0x299A);
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	DisplaySprite();
}

/* Obj56_Spike_Sub2: */
void loc_2F824(void)
{
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	if (r8(a1 + id) != ObjID_EHZBoss) {
		DeleteObject(); /* if boss non-existant */
		return;
	}
	if (BTST8(a1 + objoff_2D, 3))
		goto loc_2F88A; /* spike separated from vehicle */
	loc_2F8AA();
	if (!BTST8(a1 + objoff_2D, 1)) {
		DisplaySprite(); /* boss not moving yet (inactive) */
		return;
	}
	w8(a0 + collision_flags, col_16x16 | col_hurt); /* spike still linked to vehicle */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	w8(a0 + status, r8(a1 + status)); /* transfer positions */
	w8(a0 + render_flags, r8(a1 + render_flags));
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10); /* vertical offset */
	SETW(d0, -0x36);
	if (BTST8(a0 + status, status_npc_x_flip))
		SETW(d0, -W(d0));
	/* loc_2F878: */
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0)); /* horizontal offset */
	a1 = Ani_obj56_b;
	AnimateSprite();
	DisplaySprite();
	return;

loc_2F88A: /* spike separated from vehicle */
	SETW(d0, -3); /* velocity of spike in pixels/frame */
	if (BTST8(a0 + status, status_npc_x_flip)) /* check direction */
		SETW(d0, -W(d0));
	/* loc_2F898: */
	w16(a0 + x_pos, r16(a0 + x_pos) + W(d0));
	a1 = Ani_obj56_b;
	AnimateSprite();
	DisplaySprite();
}

void loc_2F8AA(void)
{
	if (r8(a1 + collision_property) != 1) /* hit counter, only 1 life left? */
		return;
	/* loc_2F8B4: */
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - r16(MainCharacter + x_pos));
	if ((s16)W(d0) >= 0)
		goto loc_2F8C8;
	if (BTST8(a1 + status, status_npc_x_flip)) /* Sonic right from spike */
		goto loc_2F8D2; /* spike facing right */
	return;

loc_2F8C8:
	if (!BTST8(a1 + status, status_npc_x_flip)) /* Sonic left from spike */
		goto loc_2F8D2; /* spike facing left */
	return;

loc_2F8D2:
	BSET8(a1 + objoff_2D, 3); /* flag to separate spike from vehicle */
}

/* Obj56_VehicleTop: */
void loc_2F8DA(void)
{
	a1 = r32(a0 + objoff_34); /* parent address (vehicle) */
	w32(a0 + x_pos, r32(a1 + x_pos));
	w32(a0 + y_pos, r32(a1 + y_pos));
	w8(a0 + status, r8(a1 + status)); /* update position and status */
	w8(a0 + render_flags, r8(a1 + render_flags));
	SETB(d0, r8(a1 + objoff_3E)); /* boss invincibility timer */
	if (B(d0) == 0x1F) /* boss just got hit? */
		w8(a0 + anim, 2); /* Robotnik animation when hit */
	/* loc_2F906: */
	if (r8(MainCharacter + routine) == 4) /* Sonic = ball */
		goto loc_2F916;
	if (r8(Sidekick + routine) != 4) /* Tails = ball */
		goto loc_2F924;

loc_2F916:
	if (r8(a0 + anim) != 2) /* check Eggman animation (when hit) */
		w8(a0 + anim, 3); /* Eggman animation when hurting Sonic */

loc_2F924:
	a1 = Ani_obj56_c; /* animation script */
	AnimateSprite();
	DisplaySprite();
}
