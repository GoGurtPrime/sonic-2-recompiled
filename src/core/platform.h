/*
 * What the game needs from the host: a way to end a video frame, and a few
 * services that have no original counterpart (bug-fix switches, reporting
 * code that has not been translated yet).
 */
#ifndef S2C_PLATFORM_H
#define S2C_PLATFORM_H

#include "mem.h"
#include "s2_fixes.h" /* generated: fix flags declared in src/game */

/* Draw and show the frame that follows the previous vertical interrupt,
 * wait for the next 60 Hz tick and read the controllers. `hint` is the
 * game's horizontal interrupt handler. Does not return if the user quits. */
void sys_end_frame(void (*hint)(void));

/* Called by the game's sound-driver stand-ins until the real driver exists. */
/* Test options (src/game/dev_hooks.c). --zone ZZAA starts the level in that
 * zone and act instead of the one the game chose. */
extern int dev_zone_override;
extern int dev_start_x, dev_start_y; /* --start X:Y (hex level position) */
void dev_apply_overrides(void); /* called at the end of every frame */

/* A routine that has not been translated yet was reached.
 * not_yet() reports it once and returns; not_yet_fatal() reports it and then
 * idles on the last picture, because the game cannot continue without it. */
void not_yet(const char *what);
void not_yet_fatal(const char *what);
/* The same for a call through a code pointer, known only by ROM address:
 * reported once for each address, and the call is skipped. */
void not_yet_code(u32 rom_address);

/* ---- bug fixes --------------------------------------------------------- */
/*
 * The disassembly marks the original game's bugs with a `fixBugs` switch.
 * Here each one is a named run-time flag, all off by default, so the port
 * behaves like the original unless told otherwise (--fix name, --fix all).
 */
#define FIX_LIST_MANUAL(X) \
	X(clearscreen_overrun,  "ClearScreen clears 4 bytes past the sprite table and the scroll buffer") \
	X(sfx_queue_overrun,    "sndDriverInput copies 4 queue slots into a 3-slot sound driver queue") \
	X(plc_init_order,       "RunPLC_RAM flags the pattern queue as active before it is set up") \
	X(plc_last_slot,        "ProcessDPLC_Pop never clears the 16th pattern load slot") \
	X(sega_sound_twice,     "The SEGA screen queues the SEGA chant a second time") \
	X(sega_sonic_art_offset, "SEGA screen: 16-bit overflow when locating Sonic's art to enlarge") \
	X(sega_scroll_clear_overrun, "SEGA screen: clearing the scroll buffer wipes $C04 bytes too many") \
	X(title_sprite_layers,  "Title screen: Tails and the hands are layered wrongly during the intro") \
	X(title_sonic_armless,  "Title screen: Sonic appears without arms for one frame") \
	X(cnz_saucer_clear_overrun, "Level start clears $C0 bytes too many after the CNZ saucer data") \
	X(super_sonic_kept_on_restart, "The Super Sonic flag is not cleared when a level restarts") \
	X(pause_after_game_over, "The game can be paused after player 2's Game Over or a Time Over") \
	X(water_surface_on_pause, "The water surface is cut off at the left when the game is paused") \
	X(demo_input_edges,     "Demos treat every held button as newly pressed on every frame") \
	X(teleport_flash_overrun, "The teleport flash writes one colour too many") \
	X(ehz_bottom_scroll_lines, "Emerald Hill: the bottom two lines of the background do not scroll") \
	X(spindash_camera_jerk, "The camera can jerk around after a spin dash is released") \
	X(tails_roll_camera_jolt, "The camera jolts when Tails starts or stops rolling") \
	X(initial_bg_cutoff,    "Backgrounds that are loaded once can be cut off at the top or bottom") \
	X(camera_bg3_y_init,    "Camera_BG3_Y_pos is not set when a level first loads") \
	X(anim_blocks_2p_counter, "2P animated block loader overwrites its own loop counter") \
	X(supersonic_underwater_fade, "Super Sonic's transformation does not fade the underwater palette") \
	X(supersonic_revert_frame, "Reverting from Super Sonic clears only half of the palette frame counter") \
	X(supersonic_last_frame, "Super Sonic's palette cycle skips its last frame") \
	X(ring_touch_duck_check, "Ring collision only recognises one of the ducking frames") \
	X(ring_draw_top_wrap,   "Rings vanish when halfway off the top of the screen") \
	X(ring_consumption_table_clear, "Only half of the ring consumption table is cleared at level start") \
	X(rolling_push_sensor,  "The push sensor ignores a rolling player's smaller hitbox, so shallow slopes stop him") \
	X(obj_left_wall_flip,   "Left wall collision for objects is erratic") \
	X(respawn_table_clear_overrun, "The object manager clears twice as much as the respawn table holds") \
	X(touch_duck_check,     "Object collision only recognises one of the ducking frames") \
	X(sonic_idle_anim_skips_physics, "Sonic is not moved on frames where his waiting animation changes") \
	X(wall_run_through_upside_down, "Sonic can run through walls when upside down") \
	X(skid_speed_asymmetry, "The skid animation triggers at different speeds going left and right") \
	X(pit_death_while_camera_lowers, "Sonic dies at the bottom boundary while the camera's lower limit is still moving down") \
	X(killcharacter_dangling_a2, "KillCharacter is called from the boundary and hurt code without a2 set") \
	X(rolljump_standing_hitbox, "Jumping out of a roll resets Sonic to his standing hitbox") \
	X(super_transform_keeps_rolljump, "Turning Super does not clear the rolling and roll-jump state") \
	X(air_floor_clip_from_below, "Moving sideways in the air, Sonic can snap onto a floor he is too far below") \
	X(sprite_table_overflow, "BuildSprites can write past the 80-sprite table (the 'Ashura' glitch)") \
	X(dead_multisprite_layer, "Multi-sprite objects change layer while the player is dying")

#define FIX_LIST(X) FIX_LIST_MANUAL(X) FIX_LIST_GENERATED(X)

struct Fixes {
#define X(name, description) bool name;
	FIX_LIST(X)
#undef X
};
extern struct Fixes fix;

/* name may be "all". Returns false if there is no such fix. */
bool fixes_enable(const char *name);
void fixes_print(void);

#endif
