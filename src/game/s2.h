/*
 * Shared header for the translated game code.
 *
 * Each routine here is a hand translation of the routine of the same name in
 * s2.asm (the Sonic Retro disassembly of Sonic 2 REV01). The translation is
 * deliberately literal: 68000 registers are globals (d0-d7, a0-a6), memory is
 * reached through r8/r16/r32 and w8/w16/w32 with real 68000 addresses, and
 * the original labels and comments are kept. Where the original keeps a
 * value in a register across calls, so does this.
 *
 * Conventions:
 *   - `bsr`/`jsr` become calls; `rts` becomes return.
 *   - A routine that returns a condition in the flags returns it as a bool.
 *   - `movem` register saves become SAVE_REGS / RESTORE_REGS.
 *   - Waits on hardware status bits are dropped (see vdp_status_r).
 *   - Bugs marked `fixBugs` in the disassembly are `if (fix.name)` branches.
 */
#ifndef S2_H
#define S2_H

#include "../core/mem.h"
#include "../core/platform.h"
#include "s2_symbols.h"

/* A translated routine and the ROM address of the original, for calls
 * through code pointers (call_rom). The table is generated. */
struct RomRoutine {
	u32 address;
	void (*function)(void);
};
extern const struct RomRoutine rom_routines[];
extern const unsigned rom_routine_count;

/* Prototypes of every translated routine (generated; the ones written out
 * further down are older and harmless duplicates). */
#include "s2_protos.h"

/* ---- assembler functions and macros from s2.macros.asm ------------------ */

/* makes a VDP command */
#define vdpComm(addr, type, rwd) \
	((u32)((((type) & (rwd)) & 3) << 30) | (u32)(((addr) & 0x3FFF) << 16) \
	 | (u32)((((type) & (rwd)) & 0xFC) << 2) | (u32)(((addr) & 0xC000) >> 14))

/* makes a VDP address difference */
#define vdpCommDelta(addr) ((u32)(((addr) & 0x3FFF) << 16) | (u32)(((addr) & 0xC000) >> 14))

#define make_art_tile(addr, pal, pri) \
	((u16)((((pri) & 1) << 15) | (((pal) & 3) << 13) | ((addr) & tile_mask)))
#define tiles_to_bytes(addr) (((addr) & 0x7FF) << 5)
#define planeLoc(width, col, line) ((((width) * (line)) + (col)) * 2)

/* The VDP's sprite coordinates place the top-left pixel of the screen at $80,$80,
 * these constants are to help deobfuscate that. */
#define spriteScreenPositionX(pos) (sprite_left_boundary + (pos))
#define spriteScreenPositionY(pos) (sprite_top_boundary + (pos))
#define spriteScreenPositionXCentered(pos) spriteScreenPositionX(screen_width / 2 + (pos))
#define spriteScreenPositionYCentered(pos) spriteScreenPositionY(screen_height / 2 + (pos))

/* initial dbf counter for a loop that writes n bytes, 4 or 2 at a time */
#define bytesToLcnt(n) ((n) / 4 - 1)
#define bytesToWcnt(n) ((n) / 2 - 1)

/* movem.l <registers>,-(sp) ... movem.l (sp)+,<registers> */
#define SAVE_REGS() struct M68K saved_regs = cpu
#define RESTORE_D(n) (cpu.d[n] = saved_regs.d[n])
#define RESTORE_A(n) (cpu.a[n] = saved_regs.a[n])
#define RESTORE_ALL_REGS() (cpu = saved_regs)

/* tells the Z80 to stop, and waits for it to finish stopping (acquire bus) */
static inline void stopZ80(void)
{
	w16(Z80_Bus_Request, 0x100);
}

/* tells the Z80 to start again */
static inline void startZ80(void)
{
	w16(Z80_Bus_Request, 0);
}

/* tells the VDP to copy a region of 68k memory to VRAM or CRAM or VSRAM */
static inline void dma68kToVDP(u32 source, u32 dest, u32 length, u32 type)
{
	a5 = VDP_control_port;
	w32(a5, ((0x9400 | (((length >> 1) & 0xFF00) >> 8)) << 16) | (0x9300 | ((length >> 1) & 0xFF)));
	w32(a5, ((0x9600 | (((source >> 1) & 0xFF00) >> 8)) << 16) | (0x9500 | ((source >> 1) & 0xFF)));
	w16(a5, (u16)(0x9700 | ((((source >> 1) & 0xFF0000) >> 16) & 0x7F)));
	w16(a5, (u16)(vdpComm(dest, type, DMA) >> 16));
	w16(DMA_data_thunk, (u16)vdpComm(dest, type, DMA));
	w16(a5, r16(DMA_data_thunk));
}

/* tells the VDP to fill a region of VRAM with a certain byte */
static inline void dmaFillVRAM(u32 byte, u32 addr, u32 length)
{
	a5 = VDP_control_port;
	w16(a5, 0x8F01); /* VRAM pointer increment: $0001 */
	w32(a5, ((0x9400 | (((length - 1) & 0xFF00) >> 8)) << 16) | (0x9300 | ((length - 1) & 0xFF))); /* DMA length ... */
	w16(a5, 0x9780); /* VRAM fill */
	w32(a5, vdpComm(addr, VRAM, DMA)); /* Start at ... */
	w16(VDP_data_port, (u16)(byte | (byte << 8))); /* Fill with byte */
	SETW(d1, r16(a5)); /* busy loop until the VDP is finished filling... */
	w16(a5, 0x8F02); /* VRAM pointer increment: $0002 */
}

/* fills a region of 68k RAM with 0 */
static inline void clearRAM(u32 startaddr, u32 endaddr)
{
	u32 length = (endaddr - startaddr) - (startaddr & 1);
	a1 = startaddr;
	d0 = 0;
	if (startaddr & 1) {
		w8(a1, 0);
		a1 += 1;
	}
	SETW(d1, bytesToLcnt(length));
	do {
		w32(a1, d0);
		a1 += 4;
	} while (dbf(&d1));
	if (length & 2) {
		w16(a1, 0);
		a1 += 2;
	}
	if (length & 1) {
		w8(a1, 0);
		a1 += 1;
	}
}

/* ---- translated routines ------------------------------------------------ */

/* boot.c */
void EntryPoint(void);
void GameProgram(void);

/* interrupts.c */
void V_Int(void);
void H_Int(void);
extern u32 work_cycles; /* see WaitForVint */
void WaitForVint(void);
void Do_ControllerPal(void);
void sndDriverInput(void);

/* joypad.c */
void JoypadInit(void);
void ReadJoypads(void);

/* vdp_setup.c */
void VDPSetupGame(void);
void ClearScreen(void);
void PlaneMapToVRAM_H40(void);
void PlaneMapToVRAM_H80_SpecialStage(void);
void PlaneMapToVRAM_H80_Sega(void);
void QueueDMATransfer(void);
void ProcessDMAQueue(void);

/* sound_queue.c */
void SoundDriverLoad(void);
void PlayMusic(void);
void PlaySound(void);
void PlaySound2(void);
void PlaySoundLocal(void);

/* nemesis.c */
void NemDec(void);
void NemDecToRAM(void);
void NemDecPrepare(void);
void NemDecRun(void);
void NemDecRun_writePixelLoopEntry(void);

/* enigma.c */
void EniDec(void);

/* plc.c */
void LoadPLC(void);
void LoadPLC2(void);
void ClearPLC(void);
void RunPLC_RAM(void);
void ProcessDPLC(void);
void ProcessDPLC2(void);
void RunPLC_ROM(void);

/* palette.c */
void Pal_FadeToBlack(void);
void PalLoad_ForFade(void);
void PalLoad_Now(void);
void PalLoad_Water_Now(void);
void PalLoad_Water_ForFade(void);

/* sega_screen.c */
void SegaScreen(void);
void SegaScr_VInt(void);

/* objects.c */
void call_rom(u32 address); /* jsr (aN): call translated code by its ROM address */
void RunObjects(void);
void DeleteObject(void);
void DeleteObject2(void);
void DisplaySprite(void);
void DisplaySprite2(void);
void DisplaySprite3(void);
void AnimateSprite(void);
void Adjust2PArtPointer(void);
void Adjust2PArtPointer2(void);
void LoadSubObject(void);
void LoadSubObject_Part2(void);
void LoadSubObject_Part3(void);

/* sprites.c */
void BuildSprites(void);

/* obj_sega.c */
void ObjB0(void);
void ObjB1(void);

/* title_screen.c */
void TitleScreen(void);
void loc_B272(void);
void SwScrl_Title(void);

/* obj_title.c */
void Obj0E(void);
void Obj0F(void);
void ObjC9(void);
void loc_1344C(void);
void loc_1348A(void);

/* palette.c (more) */
void Pal_FadeFromBlack(void);
void Pal_FadeFromBlack_UpdateColour(void);

void Pal_FadeToBlack_UpdateAllColours(void);

/* level.c */
void Level(void);
void PauseGame(void);
void UpdateWaterSurface(void);
void WaterEffects(void);
void MoveSonicInDemo(void);

/* interrupts.c (more) */
void Do_Updates(void);

/* camera.c */
void DeformBgLayer(void);

/* level_draw.c */
void LoadTilesAsYouMove(void);
void DrawBlockColumn(void);
void DrawBlockRow(void);
void DrawBlockRow_CustomWidth(void);
void DrawBlockRow_AbsoluteXCustomWidth(void);
void DrawBlockRow_AbsoluteXAbsoluteYCustomWidth(void);
void CalculateVRAMAddressOfBlockForPlayer1(void);
void CalculateVRAMAddressOfBlockForPlayer1_AbsoluteX(void);
void CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY(void);
void CalculateVRAMAddressOfBlockForPlayer1_AbsoluteXAbsoluteY_DoubleResolution(void);
void CalculateVRAMAddressOfBlockForPlayer2(void);
void DrawInitialBG(void);

/* kosinski.c */
void KosDec(void);

/* level_load.c */
void Level_SetPlayerMode(void);
void InitPlayers(void);
void LoadCollisionIndexes(void);
void SetLevelEndType(void);
void CheckLoadSignpostArt(void);
void LoadZoneTiles(void);
void LevelSizeLoad(void);
void loadZoneBlockMaps(void);
void ConvertCollisionArray(void);
void LoadAnimatedBlocks(void);

/* oscillate.c */
void OscillateNumInit(void);
void OscillateNumDo(void);
void ChangeRingFrame(void);

/* palcycle.c */
void PalCycle_Load(void);

void DrawSprite_Loop(void);

/* titlecard.c */
void Obj34(void);
void LoadTitleCardSS(void);
void LoadTitleCard0(void);
void LoadTitleCard(void);
void DrawLevelTitleCard(void);

/* hud.c */
void BuildHUD(void);
void BuildHUD_P1(void);
void BuildHUD_P2(void);
void AddPoints(void);
void AddPoints2(void);
void HudUpdate(void);
void Hud_Base(void);
void Hud_Lives(void);
void ContScrCounter(void);

/* rings.c */
void RingsManager(void);
void Touch_Rings(void);
void BuildRings(void);
void BuildRings_P1(void);
void BuildRings_P2(void);
void CollectRing(void);
void CollectRing_Sonic(void);
void CollectRing_Tails(void);

/* collision.c */
void AnglePos(void);
void FindFloor(void);
void FindFloor2(void);
void Ring_FindFloor(void);
void FindWall(void);
void FindWall2(void);
void CalcRoomInFront(void);
void CalcRoomOverHead(void);
void Sonic_CheckFloor(void);
void Sonic_CheckCeiling(void);
void CheckFloorDist_Part2(void);
void CheckCeilingDist_Part2(void);
void ChkFloorEdge(void);
void ChkFloorEdge_Part2(void);
void ChkFloorEdge2(void);
void ObjCheckFloorDist(void);
void FireCheckFloorDist(void);
void RingCheckFloorDist(void);
void CheckRightCeilingDist(void);
void CheckLeftCeilingDist(void);
void CheckRightWallDist(void);
void CheckRightWallDist_Part2(void);
void CheckLeftWallDist(void);
void CheckLeftWallDist_Part2(void);
void ObjCheckRightWallDist(void);
void ObjCheckCeilingDist(void);
void ObjCheckLeftWallDist(void);

/* math.c */
void RandomNumber(void);
void CalcSine(void);
void CalcAngle(void);

/* object_services.c */
void ObjectMoveAndFall(void);
void ObjectMove(void);
void MarkObjGone(void);
void MarkObjGone2(void);
void MarkObjGone3(void);
void MarkObjGone_P1(void);
void MarkObjGone_P2(void);
/* These return true when a free slot was found (a1 = the slot). */
bool AllocateObject(void);
bool AllocateObjectAfterCurrent(void);
bool AllocateObject_2P(void);

/* objects_manager.c, aniart.c, touch.c, obj_dust.c */
void ObjectsManager(void);
void AniArt_Load(void);
void TouchResponse(void);
void HurtCharacter(void);
void KillCharacter(void);
void Obj08(void);

/* obj_sonic.c */
void Obj01(void);
void CheckGameOver(void);
void Sonic_Animate(void);
void LoadSonicDynPLC(void);
void Sonic_ResetOnFloor_Part2(void);

/* not_yet.c: reached but not translated */
void SpecialStage(void);
void ContinueScreen(void);
void TwoPlayerResults(void);
void MenuScreen(void);
void EndingSequence(void);
void BuildSprites_2P(void);
void SpecialCNZBumpers(void);
void Obj79_LoadData(void);
void Check_CNZ_bumpers(void);
void DebugMode(void);
void ResumeMusic(void);
void Tails_ResetOnFloor_Part2(void);

#endif
