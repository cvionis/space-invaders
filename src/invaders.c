#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "i8080.h"
#include "SDL.h"

#undef main

#define SCREEN_WIDTH  224
#define SCREEN_HEIGHT 256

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

// @Temp: These can easily all be local variables passed to functions. 
i8080 cpu; 
u8    memory[MEM_SIZE];
u8    ports[2]; 
// Each element is 32 bits in order to store RGBA data. (Note how height and width flipped)!
u32   screen_buffer[SCREEN_HEIGHT][SCREEN_WIDTH]; 
ShiftRegister shift_reg; 

u8 Invaders_MemRead(u16 addr) {
	// @Todo: See if you can remove conditional and use a mask instead.

	// RAM mirror
	if (addr >= 0x4000 && addr <= 0x6000) {
		addr -= 0x2000;
	}
	return memory[addr];
}

void Invaders_MemWrite(u16 addr, u8 value) {
	if (addr >= 0x2000 && addr <= 0x6000) {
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

// @Todo: Consider allowing yourself to pass a void pointer so you can avoid globals and pass shift_reg as arg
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

int Invaders_Init() {
	int window_flags;

	if (SDL_Init(SDL_INIT_VIDEO < 0)) {
		SDL_LogError(0, "Failed to initialize SDL subsystems.");
		return 0;
	}

	window_flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;

	window = SDL_CreateWindow("Space Invaders", SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, window_flags);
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
	SDL_RenderSetLogicalSize(renderer, SCREEN_WIDTH, SCREEN_HEIGHT);

	screen_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, 
			SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
	if (!screen_texture) {
		fprintf(stderr, "Failed to create texture. SDL_Error: %s\n", SDL_GetError());
		return 0;
	}

	return 1;
}

void Invaders_ProcessInput(SDL_Event event) {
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

			if (bit_set) { 
				// Flip coordinates counter-clockwise.
				int col = row_byte_index + bit;
				int ccw_row = SCREEN_HEIGHT - 1 - col;
				int ccw_col = row;
				screen_buffer[ccw_row][ccw_col] = 0xFFFFFFFF; // AABBGGRR
			}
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

	SDL_RenderCopy(renderer, screen_texture, NULL, NULL);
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
		//printf("%d\n", cpu->MemRead(0x20C0));
		if (cpu->PC == 0x0ab1) {
			cpu->PC = 0x0b05;
		}
		i8080_PrintInstruction(cpu, cpu->PC, stdout);
		i8080_Execute(cpu);
		cycles_new = cpu->cycle_count; 
		cycles += (cycles_new - cycles_old); 

		// @Todo: Remove this code and replace it with something intuitive and readable.
		// This is just temporary copypasta. 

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

	int should_quit; 
	float dt, ct, pt; 

	pt = (float) SDL_GetTicks();
	should_quit = 0;

	while (!should_quit) {
		SDL_Event e; 
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_QUIT) should_quit = 1;
			//Invaders_ProcessInput(e);
		}

		// @Todo: time values don't need to be floats; SDL_GetTicks() returns an integer. 
		ct = (float) SDL_GetTicks();
		dt = (ct - pt) / 1000.0f; 
		pt = ct; 

		/*

		Invaders_ProcessInput();
		Invaders_EmulateCPU();		 // Execute instruction, generate interrupts.
		Invaders_EmulateGraphics();  // Read from VRAM and update screen buffer.
		Invaders_EmulateSounds();	 // This may be able to just be handled in portread.

		// Render screen texture

		*/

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
