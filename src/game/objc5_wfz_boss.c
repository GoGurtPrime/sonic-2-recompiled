/*
 * Object C5 - WFZ boss (laser case, laser walls, platform releaser,
 * platforms, platform hurt boxes, laser shooter, laser, Robotnik and his
 * platform).
 * s2.asm: ObjC5 (Sprite_3C442) .. ObjC5_NoHitPointsLeft.
 */
#include "s2.h"

/* moveq #signextendB(id),d0 */
#define signextendB(v) ((u32)(s32)(s8)(v))

static bool btst_m(u32 addr, unsigned bit) { return (r8(addr) >> bit) & 1; }
static bool bset_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v | (1u << bit))); return (v >> bit) & 1; }
static bool bclr_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v & ~(1u << bit))); return (v >> bit) & 1; }
static bool bchg_m(u32 addr, unsigned bit) { u8 v = r8(addr); w8(addr, (u8)(v ^ (1u << bit))); return (v >> bit) & 1; }

/* subq.w #1,objoff_2A(a0): returns the new value */
static u16 dec_2A(void)
{
	w16(a0 + objoff_2A, r16(a0 + objoff_2A) - 1);
	return r16(a0 + objoff_2A);
}

/* Sprite_3C442: */
void ObjC5(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine));
	SETW(d1, r16(ObjC5_Index + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: ObjC5_Init(); break;              /*   0 - Main loading sequence */
	case 0x02: ObjC5_LaserCase(); break;         /*   2 - Laser case (inside is laser) */
	case 0x04: ObjC5_LaserWall(); break;         /*   4 - Laser wall */
	case 0x06: ObjC5_PlatformReleaser(); break;  /*   6 - Platform releaser */
	case 0x08: ObjC5_Platform(); break;          /*   8 - Platform */
	case 0x0A: ObjC5_PlatformHurt(); break;      /*  $A - Invisible object that gets the platform's spikes to hurt Sonic */
	case 0x0C: ObjC5_LaserShooter(); break;      /*  $C - Laser shooter */
	case 0x0E: ObjC5_Laser(); break;             /*  $E - Laser */
	case 0x10: ObjC5_Robotnik(); break;          /* $10 - Robotnik */
	case 0x12: ObjC5_RobotnikPlatform(); break;  /* $12 - Platform Robotnik's on */
	default: not_yet_fatal("ObjC5: routine outside ObjC5_Index");
	}
}

void ObjC5_Init(void)
{
	LoadSubObject();
	SETB(d0, r8(a0 + subtype));
	SETB(d0, B(d0) - 0x90);
	w8(a0 + routine, B(d0));
}

/* ---- Laser case ------------------------------------------------------------ */

/* also the "mother" object */
void ObjC5_LaserCase(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_CaseIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0x00: ObjC5_CaseBoundary(); break;        /*   0 - Sets up boundaries for movement and basic things */
	case 0x02: ObjC5_CaseWaitStart(); break;       /*   2 - Waits for Sonic to start */
	case 0x04: ObjC5_CaseWaitDown(); break;        /*   4 - Waits to make the laser go down */
	case 0x06: ObjC5_CaseDown(); break;            /*   6 - Moves the case down */
	case 0x08: ObjC5_CaseXSpeed(); break;          /*   8 - Sets an X speed for the case */
	case 0x0A: ObjC5_CaseBoundaryChk(); break;     /*  $A - Checks to make sure the case doesn't go through the boundaries */
	case 0x0C: ObjC5_CaseAnimate(); break;         /*  $C - Animates the case (opening and closing) */
	case 0x0E: ObjC5_CaseLSLoad(); break;          /*  $E - Laser shooter loading */
	case 0x10: ObjC5_CaseLSDown(); break;          /* $10 - Moves the laser shooter down */
	case 0x12: ObjC5_CaseWaitLoadLaser(); break;   /* $12 - Waits to load the laser */
	case 0x14: ObjC5_CaseWaitMove(); break;        /* $14 - Waits to move (checks if laser is completely loaded (as big as it gets)) */
	case 0x16: ObjC5_CaseBoundaryLaserChk(); break;/* $16 - Checks boundaries when moving with the laser */
	case 0x18: ObjC5_CaseLSUp(); break;            /* $18 - wait for laser shooter to go back up */
	case 0x1A: ObjC5_CaseAnimate(); break;         /* $1A - Animates the case (opening and closing) */
	case 0x1C: ObjC5_CaseStartOver(); break;       /* $1C - Sets secondary routine to 8 */
	case 0x1E:                                     /* $1E - When defeated goes here (explosions and stuff) */
		if (ObjC5_CaseDefeated())
			return; /* ObjC5_End popped the return address */
		break;
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_CaseIndex");
	}
	ObjC5_HandleHits();
}

void ObjC5_CaseBoundary(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + collision_flags, col_none);
	w8(a0 + collision_property, 8); /* Hit points */
	SETW(d0, 0x442);
	w16(Camera_Max_Y_pos, W(d0));
	w16(Camera_Max_Y_pos_target, W(d0));
	SETW(d0, r16(a0 + x_pos));
	SETW(d0, W(d0) - 0x60); /* Max Left position */
	w16(a0 + objoff_34, W(d0));
	SETW(d0, W(d0) + 0xC0); /* Max Right Position */
	w16(a0 + objoff_36, W(d0));
	DisplaySprite();
}

void ObjC5_CaseWaitStart(void)
{
	Obj_GetOrientationToPlayer();
	SETW(d2, W(d2) + 0x20);
	if (W(d2) < 0x40) { /* How far away Sonic is to start the boss */
		ObjC5_CaseStart();
		return;
	}
	DisplaySprite();
}

void ObjC5_CaseStart(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_vel, 0x40); /* Speed at which the laser carrier goes down */
	a2 = ChildObject_ObjC5LaserWall;
	LoadChildObject();
	w16(a1 + x_pos, r16(a1 + x_pos) - 0x88); /* where to load the left laser wall (x) */
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x60); /* left laser wall (y) */
	a2 = ChildObject_ObjC5LaserWall;
	LoadChildObject();
	w16(a1 + x_pos, r16(a1 + x_pos) + 0x88); /* right laser wall (x) */
	w16(a1 + y_pos, r16(a1 + y_pos) + 0x60); /* right laser wall (y) */
	a2 = ChildObject_ObjC5LaserShooter;
	LoadChildObject();
	a2 = ChildObject_ObjC5PlatformReleaser;
	LoadChildObject();
	a2 = ChildObject_ObjC5Robotnik;
	LoadChildObject();
	w16(a0 + objoff_2A, 0x5A); /* How long for the boss music to start playing and the boss to start */
	d0 = signextendB(MusID_FadeOut);
	PlaySound();
	DisplaySprite();
}

void ObjC5_CaseWaitDown(void)
{
	if ((s16)dec_2A() < 0) {
		ObjC5_CaseSpeedDown();
		return;
	}
	DisplaySprite();
}

void ObjC5_CaseSpeedDown(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x60); /* How long the laser carrier goes down */
	d0 = signextendB(MusID_Boss);
	PlayMusic();
	DisplaySprite();
}

void ObjC5_CaseDown(void)
{
	if (dec_2A() == 0) {
		ObjC5_CaseStopDown();
		return;
	}
	ObjectMove();
	DisplaySprite();
}

void ObjC5_CaseStopDown(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_vel, 0); /* stop the laser carrier from going down */
	DisplaySprite();
}

void ObjC5_CaseXSpeed(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	Obj_GetOrientationToPlayer();
	SETW(d1, 0x100); /* Speed of carrier (when going back and forth before sending out laser) */
	if (W(d0) == 0)
		SETW(d1, -W(d1));
	/* ObjC5_CasePMLoader: */
	w16(a0 + x_vel, W(d1));
	bset_m(a0 + status, status_npc_misc); /* makes the platform maker load */
	w16(a0 + objoff_2A, 0x70); /* how long to go back and forth before letting out laser */
	DisplaySprite();
}

/* waits and makes sure the carrier does not go beyond the limit */
void ObjC5_CaseBoundaryChk(void)
{
	if ((s16)dec_2A() < 0) {
		ObjC5_CaseOpeningAnim();
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	if ((s16)r16(a0 + x_vel) < 0) {
		/* ObjC5_CaseBoundaryChk2: */
		if (W(d0) >= r16(a0 + objoff_34))
			goto ObjC5_CaseMoveDisplay;
	} else {
		if (W(d0) < r16(a0 + objoff_36))
			goto ObjC5_CaseMoveDisplay;
	}
	/* ObjC5_CaseNegSpeed: */
	w16(a0 + x_vel, -r16(a0 + x_vel));

ObjC5_CaseMoveDisplay:
	ObjectMove();
	DisplaySprite();
}

void ObjC5_CaseOpeningAnim(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 0);
	DisplaySprite();
}

void ObjC5_CaseAnimate(void)
{
	a1 = Ani_objC5;
	AnimateSprite();
	DisplaySprite();
}

/* loads up the laser shooter (LS) */
void ObjC5_CaseLSLoad(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0xE); /* Time the laser shooter moves down */
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object (laser shooter) */
	w8(a1 + routine_secondary, 4);
	DisplaySprite();
}

void ObjC5_CaseLSDown(void)
{
	if (dec_2A() == 0) {
		ObjC5_CaseAddCollision();
		return;
	}
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object (laser shooter) */
	w16(a1 + y_pos, r16(a1 + y_pos) + 1); /* laser shooter down speed */
	DisplaySprite();
}

void ObjC5_CaseAddCollision(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x40); /* Length before shooting laser */
	bset_m(a0 + status, status_npc_p2_standing); /* makes the hit sound and flashes happen only once when you hit it */
	bset_m(a0 + status, status_npc_p2_pushing);  /* makes sure collision gets restored */
	w8(a0 + collision_flags, col_32x32);
	DisplaySprite();
}

void ObjC5_CaseWaitLoadLaser(void)
{
	if ((s16)dec_2A() < 0) {
		ObjC5_CaseLoadLaser();
		return;
	}
	DisplaySprite();
}

void ObjC5_CaseLoadLaser(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	a2 = ChildObject_ObjC5Laser;
	LoadChildObject(); /* loads laser */
	DisplaySprite();
}

void ObjC5_CaseWaitMove(void)
{
	a1 = EXT16(r16(a0 + parent)); /* a1=object */
	if (btst_m(a1 + status, status_npc_misc)) { /* waits to check if laser fired */
		ObjC5_CaseLaserSpeed();
		return;
	}
	DisplaySprite();
}

void ObjC5_CaseLaserSpeed(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x80); /* how long to move the laser */
	Obj_GetOrientationToPlayer(); /* tests if Sonic is to the right or left */
	SETW(d1, 0x80); /* Speed when moving with laser */
	if (W(d0) == 0)
		SETW(d1, -W(d1));
	/* ObjC5_CaseLaserSpeedSet: */
	w16(a0 + x_vel, W(d1));
	DisplaySprite();
}

/* make sure you stay in range when firing laser */
void ObjC5_CaseBoundaryLaserChk(void)
{
	if ((s16)dec_2A() < 0) {
		ObjC5_CaseStopLaserDelete();
		return;
	}
	SETW(d0, r16(a0 + x_pos));
	if ((s16)r16(a0 + x_vel) < 0) {
		/* ObjC5_CaseBoundaryLaserChk2: */
		if (W(d0) >= r16(a0 + objoff_34))
			goto ObjC5_CaseLaserMoveDisplay;
	} else {
		if (W(d0) < r16(a0 + objoff_36))
			goto ObjC5_CaseLaserMoveDisplay;
	}
	/* ObjC5_CaseLaserStopMove: */
	w16(a0 + x_vel, 0); /* stop moving */

ObjC5_CaseLaserMoveDisplay:
	ObjectMove();
	DisplaySprite();
}

/* stops collision and deletes laser */
void ObjC5_CaseStopLaserDelete(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0xE); /* time for laser shooter to move back up */
	bclr_m(a0 + status, status_npc_p1_standing);
	bclr_m(a0 + status, status_npc_p2_standing);
	bclr_m(a0 + status, status_npc_p2_pushing);
	w8(a0 + collision_flags, 0); /* no more collision */
	a1 = EXT16(r16(a0 + parent)); /* a1=object (laser) */
	DeleteObject2(); /* delete the laser */
	DisplaySprite();
}

void ObjC5_CaseLSUp(void)
{
	if (dec_2A() == 0) {
		ObjC5_CaseClosingAnim();
		return;
	}
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object (laser shooter) */
	w16(a1 + y_pos, r16(a1 + y_pos) - 1);
	DisplaySprite();
}

/* sets which animation to do */
void ObjC5_CaseClosingAnim(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 1);
	DisplaySprite();
}

void ObjC5_CaseStartOver(void)
{
	w8(a0 + routine_secondary, 8);
	ObjC5_CaseXSpeed();
	DisplaySprite();
}

/* Returns true when ObjC5_End popped the caller's return address. */
bool ObjC5_CaseDefeated(void)
{
	w8(a0 + collision_flags, 0);
	w8(a0 + collision_property, 0xFF);
	bclr_m(a0 + status, status_npc_p2_pushing);
	w16(a0 + objoff_30, r16(a0 + objoff_30) - 1); /* timer */
	if ((s16)r16(a0 + objoff_30) < 0)
		return ObjC5_End();
	Boss_LoadExplosion();
	DisplaySprite();
	return false;
}

/* play music and change camera speed */
bool ObjC5_End(void)
{
	d0 = signextendB(MusID_WFZ);
	PlayMusic();
	SETW(d0, 0x720);
	w16(Camera_Max_Y_pos, W(d0));
	w16(Camera_Max_Y_pos_target, W(d0));
	DeleteObject();
	return true; /* addq.w #4,sp */
}

/* ---- Laser walls ----------------------------------------------------------- */

void ObjC5_LaserWall(void)
{
	u16 saved_x;

	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_LaserWallIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC5_LaserWallMappings(); break;   /* 0 - selects the mappings */
	case 2: ObjC5_LaserWallWaitDelete(); break; /* 2 - Waits till set to delete (when the boss is defeated) */
	case 4: ObjC5_LaserWallDelete(); break;     /* 4 - After a little time it deletes */
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_LaserWallIndex");
	}
	if (r8(a0) == 0)
		return; /* return_37A48 */
	saved_x = r16(a0 + x_pos);
	SETW(d1, 0x13);
	SETW(d2, 0x40);
	SETW(d3, 0x80);
	SETW(d4, saved_x);
	SolidObject();
}

void ObjC5_LaserWallMappings(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xC); /* loads the laser wall from the WFZ boss art */
	DisplaySprite();
}

void ObjC5_LaserWallWaitDelete(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (btst_m(a1 + status, status_npc_p1_pushing)) {
		ObjC5_LaserWallTimerSet();
		return;
	}
	if (bchg_m(a0 + objoff_2F, 0)) /* makes it "flash" if set it won't flash */
		return; /* return_37A48 */
	DisplaySprite();
}

/* sets a small timer */
void ObjC5_LaserWallTimerSet(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + objoff_30, 4);
	DisplaySprite();
}

void ObjC5_LaserWallDelete(void)
{
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return; /* return_37A48 */
	SETB(d0, r8(a0 + anim_frame_duration));
	SETB(d1, r8(a0 + anim_frame));
	SETB(d0, B(d0) + 2);
	if ((s8)B(d0) < 0) {
		w8(a0 + anim_frame_duration, B(d1));
		w8(a0 + objoff_30, r8(a0 + objoff_30) - 1);
		if ((s8)r8(a0 + objoff_30) < 0) {
			w8(a0 + objoff_30, 0x10);
			SETB(d1, B(d1) + 1);
			if (B(d1) >= 5) {
				DeleteObject();
				return;
			}
			w8(a0 + anim_frame, B(d1));
			w8(a0 + anim_frame_duration, B(d1));
		}
	}
	/* ObjC5_LaserWallDisplay: */
	bclr_m(a0 + objoff_2F, 0);
	DisplaySprite();
}

/* ---- Platform releaser ----------------------------------------------------- */

void ObjC5_PlatformReleaser(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_PlatformReleaserIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC5_PlatformReleaserInit(); break;     /* 0 - Load mappings and position */
	case 2: ObjC5_PlatformReleaserWaitDown(); break; /* 2 - Waits for laser case to move down */
	case 4: ObjC5_PlatformReleaserDown(); break;     /* 4 - Goes down until time limit is up */
	case 6: ObjC5_PlatformReleaserLoadWait(); break; /* 6 - Waits to load the platforms ... and makes sure only 3 are loaded */
	case 8: ObjC5_PlatformReleaserDelete(); break;   /* 8 - Explodes then deletes */
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_PlatformReleaserIndex");
	}
}

void ObjC5_PlatformReleaserInit(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 5);
	w16(a0 + y_pos, r16(a0 + y_pos) + 8); /* Move down a little */
	DisplaySprite();
}

void ObjC5_PlatformReleaserWaitDown(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object laser case */
	if (btst_m(a1 + status, status_npc_misc)) { /* checks if laser case is done moving down (so it starts loading the platforms) */
		ObjC5_PlatformReleaserSetDown();
		return;
	}
	DisplaySprite();
}

void ObjC5_PlatformReleaserSetDown(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x40); /* time to go down */
	w16(a0 + y_vel, 0x40);     /* speed to go down */
	DisplaySprite();
}

void ObjC5_PlatformReleaserDown(void)
{
	if (dec_2A() == 0) {
		ObjC5_PlatformReleaserStop();
		return;
	}
	ObjectMove();
	DisplaySprite();
}

void ObjC5_PlatformReleaserStop(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_vel, 0);
	w16(a0 + objoff_2A, 0x10);
	DisplaySprite();
}

void ObjC5_PlatformReleaserLoadWait(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (btst_m(a1 + status, status_npc_p1_pushing)) {
		ObjC5_PlatformReleaserDestroyP();
		return;
	}
	if (dec_2A() != 0)
		goto BranchTo8_JmpTo45_DisplaySprite;
	w16(a0 + objoff_2A, 0x80); /* Time between loading platforms */
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2E));
	SETB(d0, B(d0) + 1);
	if (!(B(d0) < 3)) /* How many platforms to load */
		d0 = 0;

	/* ObjC5_PlatformReleaserLoadP: P=Platforms */
	w8(a0 + objoff_2E, B(d0));
	if (r8(a0 + objoff_30 + EXT16(W(d0))) != 0)
		goto BranchTo8_JmpTo45_DisplaySprite;
	w8(a0 + objoff_30 + EXT16(W(d0)), 0xFF);
	a2 = ChildObject_ObjC5Platform;
	LoadChildObject();
	w8(a1 + objoff_2E, r8(a0 + objoff_2E));

BranchTo8_JmpTo45_DisplaySprite:
	DisplaySprite();
}

/* P=Platforms */
void ObjC5_PlatformReleaserDestroyP(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	bset_m(a0 + status, status_npc_p1_pushing); /* destroy platforms */
	DisplaySprite();
}

void ObjC5_PlatformReleaserDelete(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (r8(a1 + id) != ObjID_WFZBoss) {
		DeleteObject();
		return;
	}
	Boss_LoadExplosion();
	DisplaySprite();
}

/* ---- Platforms ------------------------------------------------------------- */

void ObjC5_Platform(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_PlatformIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC5_PlatformInit(); break;                /* 0 - Selects mappings, animation, y speed and loads the object that hurts Sonic */
	case 2: ObjC5_PlatformDownWait(); break;            /* 2 - Wait till the platform goes down some */
	case 4: ObjC5_PlatformTestChangeDirection(); break; /* 4 - checks if time limit is over and if so to change direction */
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_PlatformIndex");
	}
	a1 = Ani_objC5;
	AnimateSprite();
	if (r8(a0) == 0)
		return; /* return_37A48 */
	DisplaySprite();
}

void ObjC5_PlatformInit(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + anim, 3);
	w8(a0 + mapping_frame, 7);
	w16(a0 + y_vel, 0x100); /* Y speed */
	w16(a0 + objoff_2A, 0x60);
	a2 = ChildObject_ObjC5PlatformHurt; /* loads the invisible object that hurts Sonic */
	LoadChildObject();
}

/* waits for it to go down some */
void ObjC5_PlatformDownWait(void)
{
	if (ObjC5_PlatformCheckExplode())
		return;
	if (dec_2A() == 0) {
		ObjC5_PlatformLeft();
		return;
	}
	ObjC5_PlatformMakeSolid();
}

/* goes left and makes a time limit (for going left) */
void ObjC5_PlatformLeft(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x60);
	w16(a0 + x_vel, -0x100); /* X speed */
	w16(a0 + objoff_34, r16(a0 + y_pos));
	ObjC5_PlatformMakeSolid();
}

void ObjC5_PlatformTestChangeDirection(void)
{
	if (ObjC5_PlatformCheckExplode())
		return;
	if (dec_2A() == 0) {
		w16(a0 + objoff_2A, 0xC0);
		w16(a0 + x_vel, -r16(a0 + x_vel));
	}

	/* ObjC5_PlatformTestLeftRight: tests to see if a value should be added to go left or right */
	d0 = 4;
	SETW(d1, r16(a0 + y_pos));
	if (!(W(d1) < r16(a0 + objoff_34)))
		SETW(d0, -W(d0));

	/* ObjC5_PlatformChangeY: give it that curving feel */
	w16(a0 + y_vel, r16(a0 + y_vel) + W(d0));
	ObjC5_PlatformMakeSolid();
}

/* makes into a platform and moves */
void ObjC5_PlatformMakeSolid(void)
{
	u16 saved_x = r16(a0 + x_pos);

	ObjectMove();
	SETW(d1, 0x10);
	SETW(d2, 8);
	SETW(d3, 8);
	SETW(d4, saved_x);
	PlatformObject();
}

/* checks to see if platforms should explode. Returns true when
 * ObjC5_PlatformExplode popped the caller's return address. */
bool ObjC5_PlatformCheckExplode(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (btst_m(a1 + status, status_npc_p1_pushing))
		return ObjC5_PlatformExplode();
	return false;
}

bool ObjC5_PlatformExplode(void)
{
	loc_3B7BC();
	w8(a0 + id, ObjID_BossExplosion); /* load 0bj58 (explosion) */
	w8(a0 + routine, 0);
	a1 = EXT16(r16(a0 + objoff_3C)); /* a1=object (invisible hurting thing) */
	DeleteObject2();
	return true; /* addq.w #4,sp */
}

/* ---- Platform hurt box ----------------------------------------------------- */

void ObjC5_PlatformHurt(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_PlatformHurtIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC5_PlatformHurtCollision(); break;      /* 0 - Gives collision that hurts Sonic */
	case 2: ObjC5_PlatformHurtFollowPlatform(); break; /* 2 - Follows around the platform and waits to be deleted */
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_PlatformHurtIndex");
	}
}

void ObjC5_PlatformHurtCollision(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + collision_flags, col_8x8 | col_hurt);
}

void ObjC5_PlatformHurtFollowPlatform(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object (platform) */
	if (btst_m(a1 + status, status_npc_p1_pushing)) {
		DeleteObject();
		return;
	}
	w16(a0 + x_pos, r16(a1 + x_pos));
	SETW(d0, r16(a1 + y_pos));
	SETW(d0, W(d0) + 0xC);
	w16(a0 + y_pos, W(d0));
}

/* ---- Laser shooter --------------------------------------------------------- */

void ObjC5_LaserShooter(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object (laser case) */
	if (btst_m(a1 + status, status_npc_p1_pushing)) {
		DeleteObject();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_LaserShooterIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC5_LaserShooterInit(); break;   /* 0 - Loads up mappings */
	case 2: ObjC5_LaserShooterFollow(); break; /* 2 - Goes back and forth with the laser case */
	case 4: ObjC5_LaserShooterDown(); break;   /* 4 - Laser case sets it to this routine which then makes it go down */
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_LaserShooterIndex");
	}
}

void ObjC5_LaserShooterInit(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 4);
	DisplaySprite();
}

void ObjC5_LaserShooterFollow(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object (laser case) */
	w16(a0 + x_pos, r16(a1 + x_pos));
	w16(a0 + y_pos, r16(a1 + y_pos));
	DisplaySprite();
}

void ObjC5_LaserShooterDown(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object (laser case) */
	w16(a0 + x_pos, r16(a1 + x_pos));
	DisplaySprite();
}

/* ---- Laser ----------------------------------------------------------------- */

void ObjC5_Laser(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	if (btst_m(a1 + status, status_npc_p1_pushing)) {
		DeleteObject();
		return;
	}
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_LaserIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC5_LaserInit(); break;      /* 0 - Loads mappings and collision and such */
	case 2: ObjC5_LaserFlash(); break;     /* 2 - Makes the laser flash (gives the charging up effect) */
	case 4: ObjC5_LaseWaitShoot(); break;  /* 4 - Waits a little to launch the laser when it's done flickering (charging) */
	case 6: ObjC5_LaserShoot(); break;     /* 6 - Shoots down the laser untill it's fully shot out */
	case 8: ObjC5_LaserMove(); break;      /* 8 - Moves with laser case and shooter */
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_LaserIndex");
	}
	if (bchg_m(a0 + objoff_2F, 0))
		return; /* return_37A48 */
	DisplaySprite();
}

void ObjC5_LaserInit(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0xD);
	w8(a0 + priority, 4);
	w8(a0 + collision_flags, col_none);
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10);
	w8(a0 + anim_frame, 0xC);
	w16(a0 + y_pos, r16(a0 + y_pos) - 3);
}

void ObjC5_LaserFlash(void)
{
	bset_m(a0 + objoff_2F, 0);
	w8(a0 + anim_frame_duration, r8(a0 + anim_frame_duration) - 1);
	if ((s8)r8(a0 + anim_frame_duration) >= 0)
		return; /* ObjC5_LaserNoLaser */
	SETB(d0, r8(a0 + anim_frame_duration));
	SETB(d0, B(d0) + 2);
	if ((s8)B(d0) < 0) {
		SETB(d0, r8(a0 + anim_frame));
		SETB(d0, B(d0) - 1);
		if (B(d0) == 0) {
			ObjC5_LaseNext();
			return;
		}
		w8(a0 + anim_frame, B(d0));
		w8(a0 + anim_frame_duration, B(d0));
	}
	/* ObjC5_LaserFlicker: this is what makes the laser flicker before being
	 * fully loaded (covering laser shooter) */
	bclr_m(a0 + objoff_2F, 0);
	/* ObjC5_LaserNoLaser: without this the laser would just stay on the
	 * shooter not going down */
}

/* just sets up a time to wait for the laser to shoot when it's loaded and done flickering */
void ObjC5_LaseNext(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x40);
}

void ObjC5_LaseWaitShoot(void)
{
	if ((s16)dec_2A() < 0)
		ObjC5_LaseStartShooting();
}

void ObjC5_LaseStartShooting(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10);
}

void ObjC5_LaserShoot(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + objoff_2E));
	SETB(d0, B(d0) + 1);
	if (B(d0) >= 5) {
		ObjC5_LaseShotOut();
		return;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + 0x10);
	w8(a0 + objoff_2E, B(d0));
	w8(a0 + mapping_frame, r8(ObjC5_LaserMappingsData + EXT16(W(d0))));
	w8(a0 + collision_flags, r8(ObjC5_LaserCollisionData + EXT16(W(d0))));
}

/* laser is fully shot out and lets the laser case know so it moves */
void ObjC5_LaseShotOut(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0x80);
	bset_m(a0 + status, status_npc_misc);
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object (laser case) */
	bset_m(a1 + status, status_npc_p1_standing);
}

void ObjC5_LaserMove(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object */
	w16(a0 + x_pos, r16(a1 + x_pos));
}

/* ---- Robotnik -------------------------------------------------------------- */

void ObjC5_Robotnik(void)
{
	d0 = 0;
	SETB(d0, r8(a0 + routine_secondary));
	SETW(d1, r16(ObjC5_RobotnikIndex + EXT16(W(d0))));
	switch (W(d0)) {
	case 0: ObjC5_RobotnikInit(); break;    /* 0 - Loads art, animation and position */
	case 2: ObjC5_RobotnikAnimate(); break; /* 2 - Animates Robotnik and waits till the case is defeated */
	case 4: ObjC5_RobotnikDown(); break;    /* 4 - Goes down until timer is up */
	default: not_yet_fatal("ObjC5: routine_secondary outside ObjC5_RobotnikIndex");
	}
}

void ObjC5_RobotnikInit(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w8(a0 + mapping_frame, 0);
	w8(a0 + anim, 1);
	w16(a0 + x_pos, 0x2C60);
	w16(a0 + y_pos, 0x4E6);
	a2 = ChildObject_ObjC5RobotnikPlatform;
	LoadChildObject();
	DisplaySprite();
}

void ObjC5_RobotnikAnimate(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object (laser case) */
	if (btst_m(a1 + status, status_npc_p1_pushing)) {
		ObjC5_RobotnikTimer();
		return;
	}
	a1 = Ani_objC5_objC6;
	AnimateSprite();
	DisplaySprite();
}

/* Increase routine and set timer */
void ObjC5_RobotnikTimer(void)
{
	w8(a0 + routine_secondary, r8(a0 + routine_secondary) + 2);
	w16(a0 + objoff_2A, 0xC0);
	DisplaySprite();
}

void ObjC5_RobotnikDown(void)
{
	if ((s16)dec_2A() < 0) {
		ObjC5_RobotnikDelete();
		return;
	}
	w16(a0 + y_pos, r16(a0 + y_pos) + 1);
	DisplaySprite();
}

/* Deletes Robotnik and the platform he's on */
void ObjC5_RobotnikDelete(void)
{
	a1 = EXT16(r16(a0 + parent)); /* a1=object (Robotnik Platform) */
	DeleteObject2();
	DeleteObject();
}

/* Just displays the platform and move accordingly to the Robotnik object */
void ObjC5_RobotnikPlatform(void)
{
	a1 = EXT16(r16(a0 + objoff_2C)); /* a1=object (Robotnik) */
	SETW(d0, r16(a1 + y_pos));
	SETW(d0, W(d0) + 0x26);
	w16(a0 + y_pos, W(d0));
	DisplaySprite();
	/* (some unused/dead code follows in the original: at one point it
	 * appears a section of the platform was solid. It is unreachable.) */
}

/* ---- Hits ------------------------------------------------------------------ */

void ObjC5_HandleHits(void)
{
	if (r8(a0 + collision_property) == 0) {
		ObjC5_NoHitPointsLeft();
		return;
	}
	if (r8(a0 + collision_flags) != 0)
		return; /* return_3CC3A */
	if (r8(a0 + objoff_30) == 0) {
		if (!btst_m(a0 + status, status_npc_p2_pushing))
			return; /* return_3CC3A */
		w8(a0 + objoff_30, 0x20);
		SETW(d0, SndID_BossHit);
		PlaySound();
	}

	/* ObjC5_FlashSetUp: */
	a1 = Normal_palette_line2 + 2;
	d0 = 0;
	if (r16(a1) == 0)
		SETW(d0, 0xEEE);

	/* ObjC5_FlashCollisionRestore: */
	w16(a1, W(d0));
	w8(a0 + objoff_30, r8(a0 + objoff_30) - 1);
	if (r8(a0 + objoff_30) != 0)
		return; /* return_3CC3A */
	if (!btst_m(a0 + status, status_npc_p2_standing)) /* makes sure the boss doesn't need collision */
		return; /* return_3CC3A */
	w8(a0 + collision_flags, col_32x32); /* restore collision */
}

/* when the boss is defeated this tells it what to do */
void ObjC5_NoHitPointsLeft(void)
{
	d0 = 100;
	AddPoints();
	w8(a0 + collision_flags, 0);
	w16(a0 + objoff_30, 0xEF);
	w8(a0 + routine_secondary, 0x1E);
	bset_m(a0 + status, status_npc_p1_pushing);
	bclr_m(a0 + status, status_npc_p2_pushing);
}
