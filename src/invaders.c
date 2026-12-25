#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "i8080.h"
#include "SDL.h"

#undef main

#define SCREEN_WIDTH  224
#define SCREEN_HEIGHT 256
#define WINDOW_SCALE  3

// Cellophane strips stuck over the black and white monitor (rows on the rotated screen).
#define ORANGE_START 32
#define ORANGE_END   64
#define GREEN_START  184
#define GREEN_END    240

// AABBGGRR
#define COLOR_BLACK  0xFF000000
#define COLOR_WHITE  0xFFFFFFFF
#define COLOR_ORANGE 0xFF1E6EFF
#define COLOR_GREEN  0xFF50FF3C

// Screen filter
#define FILTER_SCALE   4     // Filter pixels per screen pixel
#define SCANLINE_DEPTH 0.6f  // How dark the gaps between scanlines get (0 to 1)
#define VIGNETTE_DEPTH 0.25f // How dark the corners get (0 to 1)
#define GLOW_ALPHA     10    // Strength of each glow copy (0 to 255)
#define CURVE_DEPTH    0.05f // How far the corners get pulled in (0 is flat)
#define CURVE_CELLS    16    // Rows and columns in the grid used to bend the picture

#define CLOCK_RATE 1996800   // MHz (cycles per sec)
#define FRAME_RATE 59.541985 // Frames per sec
#define CYCLES_PER_FRAME (CLOCK_RATE / FRAME_RATE)

#define MEM_SIZE   0x4000
#define VRAM_START 0x2400

typedef struct ShiftRegister {
	u8 lo, hi;
	u8 offset;
} ShiftRegister;

SDL_Window*   window;
SDL_Renderer* renderer;
SDL_Texture*  screen_texture;
SDL_Texture*  filter_texture;
SDL_Texture*  crt_texture; // The finished picture, before it gets curved

// Grid that the finished picture is stretched over.
SDL_Vertex curve_vertices[(CURVE_CELLS + 1) * (CURVE_CELLS + 1)];
int        curve_indices[CURVE_CELLS * CURVE_CELLS * 6];

// @Temp: These can easily all be local variables passed to functions.
i8080 cpu;
u8    memory[MEM_SIZE];
u8    ports[3];
// Each element is 32 bits in order to store RGBA data. (Note how height and width flipped)!
u32   screen_buffer[SCREEN_HEIGHT][SCREEN_WIDTH];
ShiftRegister shift_reg;

b32 should_quit;

u8 Invaders_MemRead(u16 addr) {
	// RAM mirror
	if (addr >= 0x4000 && addr < 0x6000) {
		addr -= 0x2000;
	}
	if (addr >= MEM_SIZE) return 0;
	return memory[addr];
}

void Invaders_MemWrite(u16 addr, u8 value) {
	// RAM mirror
	if (addr >= 0x4000 && addr < 0x6000) {
		addr -= 0x2000;
	}
	if (addr >= 0x2000 && addr < MEM_SIZE) {
		memory[addr] = value;
	}
}

u8 Invaders_PortRead(u8 port) {
	/* E.g. If the shift offset is 2:

	   -->
		 rrrrrrrr
	   hhhhhhhhllllllll
	   value = hhhhhhll	*/

	u8 value = 0xFF;
	switch (port) {
		case 1:
			value = ports[1];
			break;
		case 2:
			value = ports[2];
			break;
		// Read shift register data
		case 3:
			u16 shift = (shift_reg.hi << 8) | shift_reg.lo;
			value = ((shift & (0xFFFF >> shift_reg.offset)) << shift_reg.offset) >> 8;
			break;
	}
	return value;
}

void Invaders_PortWrite(u8 port, u8 value) {
	switch (port) {
		case 3:
			break;
		case 2:
			shift_reg.offset = value & 7;
			break;
		case 4:
			shift_reg.lo = shift_reg.hi;
			shift_reg.hi = value;
			break;
		case 5:
			break;
		case 6:
			break;
	}
}

// Fills the filter texture with the scanlines and vignette. This only needs to happen once.
int Invaders_InitFilter() {
	void* pixels;
	int   pitch;
	int   width  = SCREEN_WIDTH  * FILTER_SCALE;
	int   height = SCREEN_HEIGHT * FILTER_SCALE;

	if (SDL_LockTexture(filter_texture, NULL, &pixels, &pitch) != 0) return 0;

	for (int y = 0; y < height; ++y) {
		u32* row = (u32*) ((u8*) pixels + y * pitch);

		for (int x = 0; x < width; ++x) {
			// @Note: The monitor is mounted on its side, so its scanlines run vertically.
			// Distance from the center of the scanline (0) to its edges (-1 and 1).
			float line_dist = ((x % FILTER_SCALE) + 0.5f) / FILTER_SCALE * 2.0f - 1.0f;
			float scanline  = 1.0f - SCANLINE_DEPTH * line_dist * line_dist;

			// Distance from the center of the screen (0) to its edges (-1 and 1).
			float dist_x   = (x + 0.5f) / width  * 2.0f - 1.0f;
			float dist_y   = (y + 0.5f) / height * 2.0f - 1.0f;
			float vignette = 1.0f - VIGNETTE_DEPTH * (dist_x * dist_x + dist_y * dist_y) / 2.0f;

			u32 level = (u32) (scanline * vignette * 255.0f);
			row[x] = 0xFF000000 | (level << 16) | (level << 8) | level; // AABBGGRR
		}
	}
	SDL_UnlockTexture(filter_texture);

	return 1;
}

// Builds the grid that bends the picture like the front of a CRT. This only needs to happen once.
void Invaders_InitCurve() {
	int vertex_count = 0;
	int index_count  = 0;

	for (int row = 0; row <= CURVE_CELLS; ++row) {
		for (int col = 0; col <= CURVE_CELLS; ++col) {
			// Position in the flat picture (0 to 1).
			float u = (float) col / CURVE_CELLS;
			float v = (float) row / CURVE_CELLS;

			// Distance from the center of the screen (0) to its edges (-1 and 1).
			float dist_x = u * 2.0f - 1.0f;
			float dist_y = v * 2.0f - 1.0f;

			// Pull each edge in more the further it gets from its middle.
			float curved_x = dist_x * (1.0f - CURVE_DEPTH * dist_y * dist_y);
			float curved_y = dist_y * (1.0f - CURVE_DEPTH * dist_x * dist_x);

			SDL_Vertex vertex = { 0 };
			vertex.position.x  = (curved_x + 1.0f) / 2.0f * SCREEN_WIDTH;
			vertex.position.y  = (curved_y + 1.0f) / 2.0f * SCREEN_HEIGHT;
			vertex.color       = (SDL_Color) { 0xFF, 0xFF, 0xFF, 0xFF };
			vertex.tex_coord.x = u;
			vertex.tex_coord.y = v;
			curve_vertices[vertex_count++] = vertex;
		}
	}

	// Split each cell of the grid into two triangles.
	for (int row = 0; row < CURVE_CELLS; ++row) {
		for (int col = 0; col < CURVE_CELLS; ++col) {
			int top_left    = row * (CURVE_CELLS + 1) + col;
			int bottom_left = top_left + CURVE_CELLS + 1;

			curve_indices[index_count++] = top_left;
			curve_indices[index_count++] = top_left + 1;
			curve_indices[index_count++] = bottom_left;

			curve_indices[index_count++] = top_left + 1;
			curve_indices[index_count++] = bottom_left + 1;
			curve_indices[index_count++] = bottom_left;
		}
	}
}

int Invaders_Init() {
	int window_flags;

	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		SDL_LogError(0, "Failed to initialize SDL subsystems.");
		return 0;
	}

	window_flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;

	window = SDL_CreateWindow("Space Invaders", SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH * WINDOW_SCALE, SCREEN_HEIGHT * WINDOW_SCALE, window_flags);
	if (!window) {
		SDL_LogError(0, "Failed to create SDL window. SDL_Error: %s\n",
			SDL_GetError());
		return 0;
	}
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
	if (!renderer) {
		SDL_LogError(0, "Failed to create SDL rendering context. SDL_Error: %s\n",
			SDL_GetError());
		return 0;
	}
	SDL_SetWindowMinimumSize(window, SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_RenderSetLogicalSize(renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
	// Only scale by whole numbers so that every scanline is the same width.
	SDL_RenderSetIntegerScale(renderer, SDL_TRUE);

	screen_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
			SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
	if (!screen_texture) {
		fprintf(stderr, "Failed to create texture. SDL_Error: %s\n", SDL_GetError());
		return 0;
	}
	SDL_SetTextureScaleMode(screen_texture, SDL_ScaleModeLinear);

	filter_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
			SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH * FILTER_SCALE, SCREEN_HEIGHT * FILTER_SCALE);
	if (!filter_texture || !Invaders_InitFilter()) {
		fprintf(stderr, "Failed to create filter texture. SDL_Error: %s\n", SDL_GetError());
		return 0;
	}
	SDL_SetTextureScaleMode(filter_texture, SDL_ScaleModeLinear);
	SDL_SetTextureBlendMode(filter_texture, SDL_BLENDMODE_MOD);

	crt_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
			SDL_TEXTUREACCESS_TARGET, SCREEN_WIDTH * FILTER_SCALE, SCREEN_HEIGHT * FILTER_SCALE);
	if (!crt_texture) {
		fprintf(stderr, "Failed to create CRT texture. SDL_Error: %s\n", SDL_GetError());
		return 0;
	}
	SDL_SetTextureScaleMode(crt_texture, SDL_ScaleModeLinear);
	Invaders_InitCurve();

	return 1;
}

void Invaders_ProcessInput() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) {
			should_quit = 1;
		}

		int key = event.key.keysym.sym;

		if (event.type == SDL_KEYDOWN) {
			switch (key) {
				case SDLK_c: 	  ports[1] |= (1 << 0); break; // COIN
				case SDLK_RETURN: ports[1] |= (1 << 2); break; // P1 START
				case SDLK_SPACE:  ports[1] |= (1 << 4); break; // FIRE
				case SDLK_a:	  ports[1] |= (1 << 5); break; // LEFT
				case SDLK_d:	  ports[1] |= (1 << 6); break; // RIGHT
			}
		} else if (event.type == SDL_KEYUP) {
			switch (key) {
				case SDLK_c: 	  ports[1] &= 0xFE; break; // COIN
				case SDLK_RETURN: ports[1] &= 0xFB; break; // P1 START
				case SDLK_SPACE:  ports[1] &= 0xEF; break; // FIRE
				case SDLK_a:	  ports[1] &= 0xDF; break; // LEFT
				case SDLK_d:	  ports[1] &= 0xBF; break; // RIGHT
			}
		}
	}
}

// @Todo: Return value.
void LoadROM(u8* memory, int addr, const char* path) {
	FILE* file;
	long  filesize;
	size_t bytes_read;

	file = fopen(path, "rb");
	if (!file) {
		fputs("ERROR: Failed to open file while loading ROM\n", stderr);
		memory = NULL;
		return;
	}

	fseek(file, 0, SEEK_END);
	filesize = ftell(file);
	rewind(file);

	bytes_read = fread(memory + addr, sizeof(u8), filesize, file);
	fclose(file);

	if (bytes_read != filesize) {
		fputs("ERROR: Failed to read contents of ROM into memory buffer.\n", stderr);
		memory = NULL;
		return;
	}
}

void Invaders_UpdateScreenBuffer() {
	// For each byte in video memory...
	for (int i = 0; i < 0x1C00; ++i) {
		int row = (i * 8) / 256;
		int row_byte_index = (i * 8) % 256;
		u8  byte = memory[VRAM_START + i];

		// For each bit in the byte...
		for (u8 bit = 0; bit < 8; ++bit) {
			int bit_set = (byte & (1 << bit));

			// Flip coordinates counter-clockwise.
			int col = row_byte_index + bit;
			int ccw_row = SCREEN_HEIGHT - 1 - col;
			int ccw_col = row;

			u32 color = COLOR_WHITE;
			if (ccw_row >= ORANGE_START && ccw_row < ORANGE_END) color = COLOR_ORANGE;
			if (ccw_row >= GREEN_START  && ccw_row < GREEN_END)  color = COLOR_GREEN;

			// @Note: Unset bits are written too, so that old pixels get erased.
			screen_buffer[ccw_row][ccw_col] = (bit_set ? color : COLOR_BLACK);
		}
	}
}

void Invaders_Render() {
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0xFF);

	void* pixels;
	int   pitch;

	if (SDL_LockTexture(screen_texture, NULL, &pixels, &pitch) == 0) {
		memcpy(pixels, screen_buffer, pitch * SCREEN_HEIGHT);
	}
	SDL_UnlockTexture(screen_texture);

	// Draw the flat picture to a texture first, so that it can be curved as a whole.
	SDL_SetRenderTarget(renderer, crt_texture);
	SDL_RenderClear(renderer);

	SDL_SetTextureBlendMode(screen_texture, SDL_BLENDMODE_NONE);
	SDL_SetTextureAlphaMod(screen_texture, 0xFF);
	SDL_RenderCopy(renderer, screen_texture, NULL, NULL);

	// Glow: add faint copies of the image, each shifted by a pixel, around the original.
	SDL_SetTextureBlendMode(screen_texture, SDL_BLENDMODE_ADD);
	SDL_SetTextureAlphaMod(screen_texture, GLOW_ALPHA);
	for (int y = -1; y <= 1; ++y) {
		for (int x = -1; x <= 1; ++x) {
			SDL_Rect dest = { x * FILTER_SCALE, y * FILTER_SCALE,
				SCREEN_WIDTH * FILTER_SCALE, SCREEN_HEIGHT * FILTER_SCALE };
			if (x != 0 || y != 0) SDL_RenderCopy(renderer, screen_texture, NULL, &dest);
		}
	}

	// Darken the image with the scanlines and vignette.
	SDL_RenderCopy(renderer, filter_texture, NULL, NULL);

	// Draw the finished picture to the window, stretched over the curved grid.
	SDL_SetRenderTarget(renderer, NULL);
	SDL_RenderClear(renderer);
	SDL_RenderGeometry(renderer, crt_texture, curve_vertices, SDL_arraysize(curve_vertices),
		curve_indices, SDL_arraysize(curve_indices));
	SDL_RenderPresent(renderer);
}


void Invaders_EmulateCPU(i8080* cpu, float dt) {
	static u8 next_interrupt = 0xcf;
	/* Need to execute a certain number of cycles before giving time to other hardware.
	   We do this by counting cumulated cycles, moving onto other hardware when we reach
	   the number of cycles we expect the cpu to execute each second.

	   We expect to execute each 1996800 cycles per second, since that's the clock rate.

	   Say we have N seconds passed since the last iteration of the main loop (dt).
	   We know how to get the number of cycles to execute in those N seconds -- simply multiply
	   N by CLOCK_RATE. Since our time passed (dt) is in ms, we must convert our clock rate from
	   per second to per millisecond before multiplying by dt to get the number of cycles we need to
	   execute in this iteration of the main loop.

	   Thus, the number of cycles we should execute after dt milliseconds have passed is:
	   dt_seconds * CLOCK_RATE / 1000.0f .
	   Since our dt is in milliseconds, we can ignore the division by 1000.0f.
	 */

	int cycles, cycles_old, cycles_new, cycles_to_execute;

	cycles_to_execute = (int) (dt * CLOCK_RATE);
	cycles = 0;

	while (cycles < cycles_to_execute) {
		cycles_old = cpu->cycle_count;

		i8080_Execute(cpu);
		cycles_new = cpu->cycle_count;
		cycles += (cycles_new - cycles_old);

		// @Todo: Remove this code and replace it with something intuitive and readable.
		// This is just temporary copypasta from another emulator.

		// Generate interrupts
	 	if (cpu->cycle_count >= CYCLES_PER_FRAME / 2) {
			cpu->cycle_count -= (int) CYCLES_PER_FRAME / 2;

		  	i8080_Interrupt(cpu, next_interrupt);
		  	if (next_interrupt == 0xd7) {
				Invaders_UpdateScreenBuffer();
		  	}
		  	next_interrupt = next_interrupt == 0xcf ? 0xd7 : 0xcf;
		}
	}
}

int main(int argc, char** argv) {
	if (!Invaders_Init()) return 1;

	i8080_Init(&cpu);

	cpu.MemRead   = Invaders_MemRead;
	cpu.MemWrite  = Invaders_MemWrite;
	cpu.PortRead  = Invaders_PortRead;
	cpu.PortWrite = Invaders_PortWrite;

	LoadROM(memory, 0, "../invaders.rom");

	Invaders_UpdateScreenBuffer();

	float dt, ct, pt;

	pt = (float) SDL_GetTicks();
	should_quit = 0;

	while (!should_quit) {
		Invaders_ProcessInput();
#if 0
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_QUIT) {
				should_quit = 1;
			}
			//Invaders_ProcessInput(e);
		}
#endif

		// @Todo: time values don't need to be floats; SDL_GetTicks() returns an integer.
		ct = (float) SDL_GetTicks();
		dt = (ct - pt) / 1000.0f;
		pt = ct;

		Invaders_EmulateCPU(&cpu, dt);
		Invaders_Render();
	}

	SDL_DestroyWindow(window);
	SDL_DestroyRenderer(renderer);
	SDL_Quit();

	return 0;
}

/*

	The game is never getting past the splash screen sequence's one second delay. (addr: 0AF3)

	Turns out in the OneSecDelay routine, a NOP is in place of where a JMP to WaitOnDelay should be!
	After this absurd NOP, the game jumps back to 18d4 (the init routine!!!).

	In summary: for some reason, in OneSecDelay (0AB1), the code is suddenly at address 0002, at which
	there's a NOP, then a JMP to 18d4.


*/
