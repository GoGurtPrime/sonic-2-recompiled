/*
 * Host program: loads the ROM image for its data, opens a window with SDL
 * and runs the game. With --headless it runs without a window for a fixed
 * number of frames, which is how the port is tested.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "../core/mem.h"
#include "../core/platform.h"
#include "../core/sound_chip.h"
#include "../core/vdp.h"

void EntryPoint(void); /* the game */

static u32 framebuffer[VDP_WIDTH * VDP_HEIGHT];

static bool headless;
static bool debug_palette;
static long frame_limit = -1;
static long frame_count;
static const char *screenshot_path;
static const char *tiles_path;
static const char *ram_trace_path;
static FILE *ram_trace;
static int window_scale = 3;

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static Uint64 next_frame_time;

/* NTSC Mega Drive: 59.92 frames per second */
#define FRAME_RATE 59.92

static SDL_AudioDeviceID audio_device;
static const char *wav_path;
static FILE *wav_file;
static u32 wav_bytes;
static void write_wav_header(void);

/* ---- PNG output (uncompressed), for screenshots ------------------------- */

static u32 crc_table[256];

static u32 crc32_update(u32 crc, const u8 *data, size_t length)
{
	if (!crc_table[1]) {
		for (u32 n = 0; n < 256; n++) {
			u32 c = n;
			for (int k = 0; k < 8; k++)
				c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			crc_table[n] = c;
		}
	}
	for (size_t i = 0; i < length; i++)
		crc = crc_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
	return crc;
}

static void put_be32(u8 *out, u32 value)
{
	out[0] = (u8)(value >> 24);
	out[1] = (u8)(value >> 16);
	out[2] = (u8)(value >> 8);
	out[3] = (u8)value;
}

static void png_chunk(FILE *file, const char *type, const u8 *data, u32 length)
{
	u8 header[8];
	u8 trailer[4];
	put_be32(header, length);
	memcpy(header + 4, type, 4);
	u32 crc = crc32_update(0xFFFFFFFFu, header + 4, 4);
	crc = crc32_update(crc, data, length);
	put_be32(trailer, ~crc);
	fwrite(header, 1, 8, file);
	fwrite(data, 1, length, file);
	fwrite(trailer, 1, 4, file);
}

static bool write_png(const char *path, const u32 *pixels, int width, int height)
{
	/* zlib stream made of stored blocks, one per scanline */
	u32 row_bytes = 1 + (u32)width * 3;
	u32 size = 2 + (u32)height * (5 + row_bytes) + 4;
	u8 *data = malloc(size);
	FILE *file = fopen(path, "wb");
	if (!data || !file) {
		free(data);
		if (file)
			fclose(file);
		return false;
	}

	u8 *p = data;
	u32 adler_a = 1, adler_b = 0;
	*p++ = 0x78;
	*p++ = 0x01;
	for (int y = 0; y < height; y++) {
		u8 *row = p + 5;
		*p++ = (y == height - 1);
		*p++ = (u8)row_bytes;
		*p++ = (u8)(row_bytes >> 8);
		*p++ = (u8)~row_bytes;
		*p++ = (u8)(~row_bytes >> 8);
		*p++ = 0; /* filter: none */
		for (int x = 0; x < width; x++) {
			u32 colour = pixels[y * width + x];
			*p++ = (u8)(colour >> 16);
			*p++ = (u8)(colour >> 8);
			*p++ = (u8)colour;
		}
		for (u32 i = 0; i < row_bytes; i++) {
			adler_a = (adler_a + row[i]) % 65521;
			adler_b = (adler_b + adler_a) % 65521;
		}
	}
	put_be32(p, adler_b << 16 | adler_a);

	u8 header[13];
	put_be32(header, (u32)width);
	put_be32(header + 4, (u32)height);
	header[8] = 8;  /* bit depth */
	header[9] = 2;  /* RGB */
	header[10] = header[11] = header[12] = 0;

	fwrite("\x89PNG\r\n\x1a\n", 1, 8, file);
	png_chunk(file, "IHDR", header, 13);
	png_chunk(file, "IDAT", data, size);
	png_chunk(file, "IEND", NULL, 0);
	fclose(file);
	free(data);
	return true;
}

/* ---- shutdown ----------------------------------------------------------- */

static void finish(int status)
{
	if (debug_palette) {
		vdp_use_debug_palette();
		vdp_render_frame(framebuffer, NULL);
	}
	if (screenshot_path && !write_png(screenshot_path, framebuffer, VDP_WIDTH, VDP_HEIGHT))
		fprintf(stderr, "could not write %s\n", screenshot_path);
	if (tiles_path) {
		static u32 tiles[512 * 256];
		vdp_render_tiles(tiles);
		if (!write_png(tiles_path, tiles, 512, 256))
			fprintf(stderr, "could not write %s\n", tiles_path);
	}
	if (ram_trace)
		fclose(ram_trace);
	if (wav_file) {
		write_wav_header();
		fclose(wav_file);
	}
	if (window)
		SDL_Quit();
	exit(status);
}

/* ---- sound -------------------------------------------------------------- */

static void put_le32(u8 *out, u32 value)
{
	out[0] = (u8)value;
	out[1] = (u8)(value >> 8);
	out[2] = (u8)(value >> 16);
	out[3] = (u8)(value >> 24);
}

/* The WAV header, written once with no length and again on exit. */
static void write_wav_header(void)
{
	u8 header[44] = "RIFF";
	put_le32(header + 4, 36 + wav_bytes);
	memcpy(header + 8, "WAVEfmt ", 8);
	put_le32(header + 16, 16);
	header[20] = 1;                      /* PCM */
	header[22] = 2;                      /* stereo */
	put_le32(header + 24, SOUND_RATE);
	put_le32(header + 28, SOUND_RATE * 4);
	header[32] = 4;                      /* bytes per frame */
	header[34] = 16;                     /* bits per sample */
	memcpy(header + 36, "data", 4);
	put_le32(header + 40, wav_bytes);
	fseek(wav_file, 0, SEEK_SET);
	fwrite(header, 1, sizeof header, wav_file);
}

/* Produces one video frame's worth of sound and hands it to the sound card
 * (and to the --wav file). */
static void play_frame_of_sound(void)
{
	static s16 samples[2 * 2048];
	static double owed; /* fractions of a sample carried to the next frame */

	owed += SOUND_RATE / FRAME_RATE;
	int count = (int)owed;
	owed -= count;

	if (audio_device) {
		/* The sound card and the frame timer do not run at exactly the same
		 * speed. Keep about three frames queued: make slightly more or less
		 * sound (at most 1%) to steer back towards that. */
		int frame_bytes = (int)(SOUND_RATE / FRAME_RATE) * 4;
		int queued = (int)SDL_GetQueuedAudioSize(audio_device);
		int error = frame_bytes * 3 - queued;
		int adjust = error / (4 * 100);
		int limit = count / 100;
		if (adjust > limit) adjust = limit;
		if (adjust < -limit) adjust = -limit;
		count += adjust;
		if (queued > frame_bytes * 12) {
			/* far too much (the window was dragged, or the game ran fast) */
			SDL_ClearQueuedAudio(audio_device);
		}
	}
	if (count > 2048)
		count = 2048;

	sound_chip_render(samples, count);
	if (audio_device)
		SDL_QueueAudio(audio_device, samples, (Uint32)count * 4);
	if (wav_file) {
		/* the samples are in host order; this port runs on little-endian hosts */
		fwrite(samples, 4, (size_t)count, wav_file);
		wav_bytes += (u32)count * 4;
	}
}

/* ---- frames ------------------------------------------------------------- */

/* Game controllers, through SDL's GameController API (XInput, Raw Input and
 * HIDAPI on Windows, evdev on Linux, IOKit on macOS). The first controller
 * plugged in is player 1, the second player 2. The bottom row of face
 * buttons is laid out like the Mega Drive's A, B, C: X/Square = A,
 * A/Cross = B, B/Circle = C. Y/Triangle is A as well. */
static SDL_GameController *controllers[2];

static void open_controller(int device)
{
	if (!SDL_IsGameController(device))
		return;
	for (int i = 0; i < 2; i++) {
		if (!controllers[i]) {
			controllers[i] = SDL_GameControllerOpen(device);
			if (controllers[i])
				fprintf(stderr, "controller %d: %s\n", i + 1,
				        SDL_GameControllerName(controllers[i]));
			return;
		}
	}
}

static void close_controller(SDL_JoystickID id)
{
	for (int i = 0; i < 2; i++) {
		if (controllers[i] &&
		    SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controllers[i])) == id) {
			SDL_GameControllerClose(controllers[i]);
			controllers[i] = NULL;
		}
	}
}

static u8 read_controller(SDL_GameController *c)
{
	if (!c)
		return 0;
	const int dead_zone = 16000;
	int x = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX);
	int y = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY);
	u8 buttons = 0;
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_UP)    || y < -dead_zone) buttons |= 0x01;
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_DOWN)  || y >  dead_zone) buttons |= 0x02;
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_LEFT)  || x < -dead_zone) buttons |= 0x04;
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || x >  dead_zone) buttons |= 0x08;
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_A)) buttons |= 0x10; /* B */
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_B)) buttons |= 0x20; /* C */
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_X)) buttons |= 0x40; /* A */
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_Y)) buttons |= 0x40; /* A */
	if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_START)) buttons |= 0x80;
	return buttons;
}

/* Keyboard and the first controller both drive player 1. */
static void read_input(void)
{
	const Uint8 *keys = SDL_GetKeyboardState(NULL);
	u8 buttons = 0;
	if (keys[SDL_SCANCODE_UP])     buttons |= 0x01;
	if (keys[SDL_SCANCODE_DOWN])   buttons |= 0x02;
	if (keys[SDL_SCANCODE_LEFT])   buttons |= 0x04;
	if (keys[SDL_SCANCODE_RIGHT])  buttons |= 0x08;
	if (keys[SDL_SCANCODE_S])      buttons |= 0x10; /* B */
	if (keys[SDL_SCANCODE_D])      buttons |= 0x20; /* C */
	if (keys[SDL_SCANCODE_A])      buttons |= 0x40; /* A */
	if (keys[SDL_SCANCODE_RETURN]) buttons |= 0x80; /* Start */
	pad_buttons[0] = buttons | read_controller(controllers[0]);
	pad_buttons[1] = read_controller(controllers[1]);
}

static void present(void)
{
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT)
			finish(0);
		if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
			finish(0);
		if (event.type == SDL_CONTROLLERDEVICEADDED)
			open_controller(event.cdevice.which);
		if (event.type == SDL_CONTROLLERDEVICEREMOVED)
			close_controller(event.cdevice.which);
	}
	read_input();

	SDL_UpdateTexture(texture, NULL, framebuffer, VDP_WIDTH * sizeof(u32));
	SDL_RenderClear(renderer);
	SDL_RenderCopy(renderer, texture, NULL, NULL);
	SDL_RenderPresent(renderer);

	Uint64 frequency = SDL_GetPerformanceFrequency();
	Uint64 frame_ticks = (Uint64)((double)frequency / FRAME_RATE);
	Uint64 now = SDL_GetPerformanceCounter();
	if (now < next_frame_time) {
		Uint64 wait_ms = (next_frame_time - now) * 1000 / frequency;
		if (wait_ms > 1)
			SDL_Delay((Uint32)(wait_ms - 1));
		while (SDL_GetPerformanceCounter() < next_frame_time)
			;
	} else if (now > next_frame_time + frame_ticks * 4) {
		next_frame_time = now; /* fell far behind: do not try to catch up */
	}
	next_frame_time += frame_ticks;
}

/* Button presses given on the command line (--press), for testing. */
static struct {
	long first, last; /* frames, inclusive */
	u8 buttons;
} presses[64];
static int press_count;

static bool add_press(const char *text)
{
	long frame, length = 2;
	char names[16];
	if (press_count >= 64 || sscanf(text, "%ld:%15[A-Za-z]:%ld", &frame, names, &length) < 2)
		return false;
	u8 buttons = 0;
	for (const char *name = names; *name; name++) {
		const char *found = strchr("UDLRBCAS", toupper((unsigned char)*name));
		if (!found)
			return false;
		buttons |= 1 << (found - "UDLRBCAS");
	}
	presses[press_count].first = frame;
	presses[press_count].last = frame + length - 1;
	presses[press_count].buttons = buttons;
	press_count++;
	return true;
}

void sys_end_frame(void (*hint)(void))
{
	dev_apply_overrides();
	vdp_render_frame(framebuffer, hint);
	sound_driver_frame();
	if (audio_device || wav_file)
		play_frame_of_sound();

	if (ram_trace)
		fwrite(ram, 1, sizeof ram, ram_trace);
	frame_count++;
	if (frame_limit >= 0 && frame_count >= frame_limit)
		finish(0);
	if (!headless)
		present();
	else
		pad_buttons[0] = 0;
	for (int i = 0; i < press_count; i++)
		if (frame_count >= presses[i].first && frame_count <= presses[i].last)
			pad_buttons[0] |= presses[i].buttons;
}

/* ---- untranslated code -------------------------------------------------- */

void not_yet(const char *routine)
{
	static const char *reported[64];
	static int count;
	for (int i = 0; i < count; i++)
		if (reported[i] == routine)
			return;
	if (count < 64)
		reported[count++] = routine;
	fprintf(stderr, "not translated yet: %s (skipped)\n", routine);
}

void not_yet_fatal(const char *routine)
{
	fprintf(stderr, "not translated yet: %s (frame %ld). The game stops here.\n",
		routine, frame_count);
	if (headless)
		finish(2);
	for (;;)
		sys_end_frame(NULL);
}

void not_yet_code(u32 rom_address)
{
	static u32 reported[64];
	static int count;
	for (int i = 0; i < count; i++)
		if (reported[i] == rom_address)
			return;
	if (count < 64)
		reported[count++] = rom_address;
	fprintf(stderr, "not translated yet: code at ROM address $%06X (skipped)\n", rom_address);
}

/* ---- startup ------------------------------------------------------------ */

static bool load_rom(const char *path)
{
	FILE *file = fopen(path, "rb");
	if (!file)
		return false;
	size_t size = fread(rom, 1, ROM_SIZE, file);
	fclose(file);
	if (size < 0x200 || memcmp(rom + 0x100, "SEGA", 4) != 0) {
		fprintf(stderr, "%s is not a Mega Drive ROM image\n", path);
		exit(1);
	}
	return true;
}

static void usage(void)
{
	puts("usage: s2c [options]\n"
	     "  --rom FILE          Sonic 2 (REV01) ROM image, the source of all game data.\n"
	     "                      Default: s2built.bin here or in ../s2disasm\n"
	     "  --scale N           window size multiplier (default 3)\n"
	     "  --region us|jp|eu   console region (default us)\n"
	     "  --fix NAME          enable a bug fix; NAME may be 'all'. Fixes:");
	fixes_print();
	puts("testing:\n"
	     "  --headless          run without a window\n"
	     "  --frames N          stop after N frames\n"
	     "  --screenshot FILE   write the last frame as a PNG on exit\n"
	     "  --tiles FILE        write the contents of VRAM as tiles on exit\n"
	     "  --debug-palette     take the screenshot with a fixed colour ramp, not the game's palette\n"
	     "  --ram-trace FILE    append the 64K of work RAM after every frame\n"
	     "  --trace-sound       print sound requests\n"
	     "  --wav FILE          write the sound to a WAV file");
}

int main(int argc, char **argv)
{
	const char *rom_path = NULL;

	for (int i = 1; i < argc; i++) {
		const char *arg = argv[i];
		const char *value = i + 1 < argc ? argv[i + 1] : NULL;
		if (!strcmp(arg, "--headless")) {
			headless = true;
		} else if (!strcmp(arg, "--trace-sound")) {
			sound_driver_trace(true);
		} else if (!strcmp(arg, "--debug-palette")) {
			debug_palette = true;
		} else if (!strcmp(arg, "--help") || !strcmp(arg, "-h")) {
			usage();
			return 0;
		} else if (!value) {
			usage();
			return 1;
		} else if (!strcmp(arg, "--rom")) {
			rom_path = value; i++;
		} else if (!strcmp(arg, "--scale")) {
			window_scale = atoi(value); i++;
		} else if (!strcmp(arg, "--frames")) {
			frame_limit = atol(value); i++;
		} else if (!strcmp(arg, "--start")) {
			if (!value || sscanf(value, "%x:%x", (unsigned *)&dev_start_x, (unsigned *)&dev_start_y) != 2) {
				fprintf(stderr, "bad --start (want X:Y in hex)\n");
				return 1;
			}
			i++;
		} else if (!strcmp(arg, "--zone")) {
			dev_zone_override = (int)strtol(value, NULL, 16); i++;
		} else if (!strcmp(arg, "--press")) {
			if (!add_press(value)) {
				fprintf(stderr, "bad --press '%s'\n", value);
				return 1;
			}
			i++;
		} else if (!strcmp(arg, "--screenshot")) {
			screenshot_path = value; i++;
		} else if (!strcmp(arg, "--tiles")) {
			tiles_path = value; i++;
		} else if (!strcmp(arg, "--wav")) {
			wav_path = value; i++;
		} else if (!strcmp(arg, "--ram-trace")) {
			ram_trace_path = value; i++;
		} else if (!strcmp(arg, "--region")) {
			if (!strcmp(value, "jp"))      hw_version = 0x20;
			else if (!strcmp(value, "eu")) hw_version = 0xE0;
			else                           hw_version = 0xA0;
			i++;
		} else if (!strcmp(arg, "--fix")) {
			if (!fixes_enable(value)) {
				fprintf(stderr, "unknown fix '%s'\n", value);
				return 1;
			}
			i++;
		} else {
			usage();
			return 1;
		}
	}

	if (rom_path) {
		if (!load_rom(rom_path)) {
			fprintf(stderr, "cannot open %s\n", rom_path);
			return 1;
		}
	} else if (!load_rom("s2built.bin") && !load_rom("../s2disasm/s2built.bin")
	           && !load_rom("../../s2disasm/s2built.bin")) {
		fprintf(stderr, "No ROM image found. Build s2disasm, or pass --rom FILE.\n");
		return 1;
	}

	if (ram_trace_path) {
		ram_trace = fopen(ram_trace_path, "wb");
		if (!ram_trace) {
			fprintf(stderr, "cannot write %s\n", ram_trace_path);
			return 1;
		}
	}

	if (wav_path) {
		wav_file = fopen(wav_path, "wb");
		if (!wav_file) {
			fprintf(stderr, "cannot write %s\n", wav_path);
			return 1;
		}
		write_wav_header();
	}

	if (!headless) {
		if (window_scale < 1)
			window_scale = 1;
		if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
			fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
			return 1;
		}
		window = SDL_CreateWindow("Sonic 2", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
			VDP_WIDTH * window_scale, VDP_HEIGHT * window_scale, SDL_WINDOW_RESIZABLE);
		renderer = window ? SDL_CreateRenderer(window, -1, 0) : NULL;
		if (!renderer) {
			fprintf(stderr, "SDL: %s\n", SDL_GetError());
			return 1;
		}
		SDL_RenderSetLogicalSize(renderer, VDP_WIDTH, VDP_HEIGHT);
		texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
			SDL_TEXTUREACCESS_STREAMING, VDP_WIDTH, VDP_HEIGHT);
		next_frame_time = SDL_GetPerformanceCounter();

		SDL_AudioSpec want = { 0 };
		want.freq = SOUND_RATE;
		want.format = AUDIO_S16SYS;
		want.channels = 2;
		want.samples = 512;
		audio_device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
		if (audio_device)
			SDL_PauseAudioDevice(audio_device, 0);
		else
			fprintf(stderr, "no sound: %s\n", SDL_GetError());
	}

	sound_chip_reset();

	vdp_reset();
	EntryPoint(); /* never returns */
	return 0;
}
