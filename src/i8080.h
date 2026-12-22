#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MNEUMONIC_LEN 16

// @Todo: Move these outta here!
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int b32;

// @Todo: Nah.
typedef enum { false, true } bool; 

typedef union RegPair {
	u16 w;
	struct { u8 l, h; };
} RegPair;

typedef struct DisassemblyInfo {
	char mneumonic[MNEUMONIC_LEN];
	u16  bytes_to_read;
} DisassemblyInfo;

typedef u8   (*IOReadHandler)  (u8 port); 
typedef void (*IOWriteHandler) (u8 port, u8 value); 
typedef u8   (*MemoryReadHandler)  (u16 addr);
typedef void (*MemoryWriteHandler) (u16 addr, u8 value);

typedef struct i8080 {
	RegPair  BC;
	RegPair  DE;
	RegPair  HL;
	u16 PC;
	u16 SP; 
	u8  A; 

	// @Todo: Store flags in a single value similar to that used in low nibble of PSW?
	// Or in a flags struct/array consisting of either bit fields or uint8's. 
	u32 flag_zps;  
	u32 flag_cy; 	
	u32 flag_ac; 	

	u8  interrupt_instr;
	u32 interrupt_enabled;
	u32 interrupt_pending; 
	u32 serve_interrupt; 
	u32 halted; 

	u32 cycle_count;
	u32 instr_count;

	MemoryReadHandler  MemRead;
	MemoryWriteHandler MemWrite;

	IOReadHandler  PortRead;
	IOWriteHandler PortWrite;
} i8080;

// @Todo: Explicitly inline these. 

void i8080_Init(i8080* c);
void i8080_Execute(i8080* c);
void i8080_Interrupt(i8080* c, u8 opcode);

void i8080_PrintInstruction(i8080* c, u16 addr, FILE* output);
void i8080_PrintDebugInfo(i8080* c, FILE* stream);

void i8080_Jmp(i8080* c, u16 addr);
void i8080_Ret(i8080* c);
void i8080_Call(i8080* c, u16 addr);
void i8080_RST(i8080* c, int n);

void i8080_JmpCond(i8080* c,  u16 addr, bool condition);
void i8080_CallCond(i8080* c, u16 addr, bool condition);
void i8080_RetCond(i8080* c, bool condition);

void i8080_Add(i8080* c, u8 value, u32 carry);
void i8080_Sub(i8080* c, u8 value, u32 carry);
void i8080_Cmp(i8080* c, u8 value); 

void i8080_And(i8080* c, u8 value);
void i8080_Xor(i8080* c, u8 value);
void i8080_Or(i8080* c, u8 value);

void i8080_StackPush(i8080* c, u16 data);
u16  i8080_StackPop(i8080* c);

void i8080_Dad(i8080* c, u16 reg);

void i8080_PushPSW(i8080* c); 
void i8080_PopPSW(i8080* c); 

void i8080_Shld(i8080* c, u16 addr);
void i8080_Lhld(i8080* c, u16 addr);

u8 i8080_Inr(i8080* c, u8 reg);
u8 i8080_Dcr(i8080* c, u8 reg);

void i8080_Rlc(i8080* c); 
void i8080_Rrc(i8080* c); 
void i8080_Ral(i8080* c); 
void i8080_Rar(i8080* c); 

void i8080_Daa(i8080* c);

void i8080_Xthl(i8080* c);
void i8080_Xchg(i8080* c);

u16 Op16(i8080* c);
u8  Op8(i8080* c);

void i8080_SetZPS(i8080* c, u8 value);
void i8080_GetZPS(i8080* c, u32* z, u32* p, u32* s);
u32  i8080_FlagZ(i8080* c);
u32  i8080_FlagP(i8080* c);
u32  i8080_FlagS(i8080* c);

int Parity(u8 byte);

// @Note: This intrinsic is not portable.
#define Pair(h, l) (_byteswap_ushort(h) | (l))
#define WordHiByte(w) (((w) & 0xFF00) >> 8)
#define WordLoByte(w) ((w) & 0x00FF)
