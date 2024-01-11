#include "i8080.h"

#define MEM_OLD 0

u32 ZPS_table[256];

u8 opcode_cycles[256] = {
 // 0  1   2   3   4   5   6   7   8   9  A   B   C   D   E  F
    4, 10, 7,  5,  5,  5,  7,  4,  4, 10, 7,  5,  5,  5,  7, 4,  // 0
    4, 10, 7,  5,  5,  5,  7,  4,  4, 10, 7,  5,  5,  5,  7, 4,  // 1
    4, 10, 16, 5,  5,  5,  7,  4,  4, 10, 16, 5,  5,  5,  7, 4,  // 2
    4, 10, 13, 5,  10, 10, 10, 4,  4, 10, 13, 5,  5,  5,  7, 4,  // 3
    5, 5,  5,  5,  5,  5,  7,  5,  5, 5,  5,  5,  5,  5,  7, 5,  // 4
    5, 5,  5,  5,  5,  5,  7,  5,  5, 5,  5,  5,  5,  5,  7, 5,  // 5
    5, 5,  5,  5,  5,  5,  7,  5,  5, 5,  5,  5,  5,  5,  7, 5,  // 6
    7, 7,  7,  7,  7,  7,  7,  7,  5, 5,  5,  5,  5,  5,  7, 5,  // 7
    4, 4,  4,  4,  4,  4,  7,  4,  4, 4,  4,  4,  4,  4,  7, 4,  // 8
    4, 4,  4,  4,  4,  4,  7,  4,  4, 4,  4,  4,  4,  4,  7, 4,  // 9
    4, 4,  4,  4,  4,  4,  7,  4,  4, 4,  4,  4,  4,  4,  7, 4,  // A
    4, 4,  4,  4,  4,  4,  7,  4,  4, 4,  4,  4,  4,  4,  7, 4,  // B
    5, 10, 10, 10, 11, 11, 7,  11, 5, 10, 10, 10, 11, 17, 7, 11, // C
    5, 10, 10, 10, 11, 11, 7,  11, 5, 10, 10, 10, 11, 17, 7, 11, // D
    5, 10, 10, 18, 11, 11, 7,  11, 5, 5,  10, 4,  11, 17, 7, 11, // E
    5, 10, 10, 4,  11, 11, 7,  11, 5, 5,  10, 4,  11, 17, 7, 11  // F
};

// @Todo: Improve mneumonic formatting (remove hashes, add tabs)
DisassemblyInfo disass_table[] = {
	{ "NOP", 0 }, { "LXI B,#", 2 }, { "STAX B", 0 }, { "INX B", 0 },
    { "INR B", 0 }, { "DCR B", 0 }, { "MVI B,#", 1 } , { "RLC" , 0 }, { "???", 0 }, 
	{ "DAD B", 0 }, { "LDAX B", 0 }, { "DCX B", 0 }, { "INR C", 0 }, { "DCR C", 0 }, 
	{ "MVI C,#", 1 }, { "RRC", 0 }, { "???", 0 }, { "LXI D,#", 2 }, { "STAX D", 0 }, 
	{ "INX D", 0 }, {"INR D", 0 }, { "DCR D", 0 }, { "MVI D,#", 1 }, { "RAL", 0 },
	{ "???", 0 }, { "DAD D", 0 }, { "LDAX D", 0 }, { "DCX D", 0 }, { "INR E", 0 }, 
	{ "DCR E", 0 }, { "MVI E,#", 1 }, { "RAR", 0 }, { "???", 0 }, { "LXI H,#", 2 }, 
	{ "SHLD", 2 }, { "INX H", 0 }, { "INR H", 0 }, { "DCR H", 0 },  { "MVI H,#", 1 },  
	{ "DAA", 0 }, { "???", 0 }, { "DAD H", 0 }, { "LHLD", 2 }, { "DCX H", 0 },
    { "INR L", 0 }, { "DCR L", 0 }, { "MVI L,#", 1 },  { "CMA", 0 }, { "???", 0 }, 
	{ "LXI SP,#", 2 }, { "STA $", 2 }, { "INX SP", 0 }, { "INR M", 0 }, { "DCR M", 0 }, 
	{ "MVI M,#", 1 }, { "STC", 0 }, { "???", 0 }, { "DAD SP", 0 }, { "LDA $", 2 }, 
	{ "DCX SP", 0 }, { "INR A", 0 }, { "DCR A",  0 }, { "MVI A,#", 1 }, { "CMC", 0 }, 
	{ "MOV B,B", 0 }, { "MOV B,C", 0 }, { "MOV B,D", 0 }, { "MOV B,E", 0 }, 
	{ "MOV B,H",  0}, { "MOV B,L", 0 }, { "MOV B,M", 0 }, { "MOV B,A", 0 }, { "MOV C,B", 0 }, 
	{ "MOV C,C", 0 }, { "MOV C,D", 0 }, { "MOV C,E", 0 }, { "MOV C,H", 0 }, { "MOV C,L", 0 }, 
	{ "MOV C,M", 0 }, { "MOV C,A", 0 }, { "MOV D,B", 0 }, { "MOV D,C", 0 }, { "MOV D,D", 0 }, 
	{ "MOV D,E", 0 }, { "MOV D,H", 0 }, { "MOV D,L", 0 }, { "MOV D,M", 0 }, { "MOV D,A", 0 },
    { "MOV E,B", 0 }, { "MOV E,C", 0 }, { "MOV E,D", 0 }, { "MOV E,E", 0 }, { "MOV E,H", 0 }, 
	{ "MOV E,L", 0 }, { "MOV E,M", 0 }, { "MOV E,A", 0 }, { "MOV H,B", 0 }, { "MOV H,C", 0 }, 
	{ "MOV H,D", 0 }, { "MOV H,E", 0 }, { "MOV H,H", 0 }, { "MOV H,L", 0 }, { "MOV H,M", 0 }, 
	{ "MOV H,A", 0 }, { "MOV L,B", 0 }, { "MOV L,C", 0 }, { "MOV L,D", 0 }, { "MOV L,E", 0 }, 
	{ "MOV L,H", 0 }, { "MOV L,L", 0 }, { "MOV L,M", 0 }, { "MOV L,A", 0 }, { "MOV M,B", 0 }, 
	{ "MOV M,C", 0 }, { "MOV M,D", 0 }, { "MOV M,E", 0 }, { "MOV M,H", 0 }, { "MOV M,L", 0 }, 
	{ "HLT", 0 }, { "MOV M,A", 0 }, { "MOV A,B", 0 }, { "MOV A,C", 0 }, { "MOV A,D", 0 }, 
	{ "MOV A,E", 0 }, { "MOV A,H", 0 }, { "MOV A,L", 0 }, { "MOV A,M", 0 }, { "MOV A,A", 0 }, { "ADD B", 0 }, 
	{ "ADD C", 0 }, { "ADD D", 0 }, { "ADD E", 0 }, { "ADD H", 0 }, { "ADD L", 0 }, { "ADD M", 0 }, 
	{ "ADD A", 0 }, { "ADC B", 0 }, { "ADC C", 0 }, { "ADC D", 0 }, { "ADC E", 0 }, { "ADC H", 0 }, 
	{ "ADC L", 0 }, { "ADC M", 0 }, { "ADC A", 0 }, { "SUB B", 0 }, { "SUB C", 0 }, { "SUB D", 0 }, 
	{ "SUB E", 0 }, { "SUB H", 0 }, { "SUB L", 0 }, { "SUB M", 0 }, { "SUB A", 0 }, { "SBB B", 0 }, 
	{ "SBB C", 0 }, { "SBB D", 0 }, { "SBB E", 0 }, { "SBB H", 0 }, { "SBB L", 0 }, { "SBB M", 0 }, 
	{ "SBB A", 0 }, { "ANA B", 0 }, { "ANA C", 0 }, { "ANA D", 0 }, { "ANA E", 0 }, { "ANA H", 0 }, 
	{ "ANA L", 0 }, { "ANA M", 0 }, { "ANA A", 0 }, { "XRA B", 0 }, { "XRA C", 0 }, { "XRA D", 0 }, 
	{ "XRA E", 0 }, { "XRA H", 0 }, { "XRA L", 0 }, { "XRA M", 0 }, { "XRA A", 0 }, { "ORA B", 0 }, 
	{ "ORA C", 0 }, { "ORA D", 0 }, { "ORA E", 0 }, { "ORA H", 0 }, { "ORA L", 0 }, { "ORA M", 0 }, 
	{ "ORA A", 0 }, { "CMP B", 0 }, { "CMP C", 0 }, { "CMP D", 0 }, { "CMP E", 0 }, { "CMP H", 0 }, 
	{ "CMP L", 0 }, { "CMP M", 0 }, { "CMP A", 0 }, { "RNZ", 0 }, { "POP B", 0 }, { "JNZ $", 2 }, 
	{ "JMP $", 2 }, { "CNZ $", 2 },  { "PUSH B", 0 }, { "ADI #", 1 }, { "RST 0", 0 }, { "RZ", 0 }, 
	{ "RET", 0 }, {  "JZ $", 2 }, { "???", 0 }, { "CZ $", 2 }, { "CALL $", 2 },  { "ACI #", 1 }, 
	{ "RST 1", 0 },  { "RNC", 0 }, { "POP D", 0 }, { "JNC $", 2 }, { "OUT ", 1 }, { "CNC $", 2 }, 
	{ "PUSH D", 0 }, { "SUI #", 1 }, { "RST 2", 0 }, { "RC", 0 }, { "???", 0 }, { "JC $", 2 }, 
	{ "IN ", 1 }, { "CC $", 2 }, { "???", 0 }, { "SBI #", 1 }, { "RST 3", 0 }, { "RPO", 0 }, 
	{ "POP H", 0 }, { "JPO $", 2 }, { "XTHL", 0 },  { "CPO $", 2 }, { "PUSH H", 0 }, { "ANI #", 1 }, 
	{ "RST 4", 0 }, { "RPE", 0 }, { "PCHL", 0 }, { "JPE $", 2 }, { "XCHG", 0 }, { "CPE $", 2 }, 
	{ "???", 0 }, { "XRI #", 1 }, { "RST 5", 0 }, { "RP", 0 }, { "POP PSW", 0 }, { "JP $", 2 }, 
	{ "DI", 0 }, { "CP $", 2 }, { "PUSH PSW", 0 }, { "ORI #", 1 }, { "RST 6", 0 }, { "RM", 0 }, 
	{ "SPHL", 0 }, { "JM $", 2 }, { "EI", 0 }, { "CM $", 2 }, { "???", 0 }, { "CPI #", 1 }, { "RST 7", 0 }
};

void i8080_Execute(i8080* c) 
{
	u8 opcode; 

	if (c->serve_interrupt) {
		opcode = c->interrupt_instr;
		c->serve_interrupt = 0;
		c->halted = 0;
	} else {
		if (c->halted) return; 
#if MEM_OLD
		opcode = c->memory[c->PC++];
#else
		opcode = c->MemRead(c->PC++);
#endif
	}

	if (c->interrupt_enabled && c->interrupt_pending) {
		c->serve_interrupt   = 1;
		c->interrupt_enabled = 0;
		c->interrupt_pending = 0;
	}

	c->cycle_count += opcode_cycles[opcode];
	c->instr_count++;

	switch (opcode) {
		// NOP
		case 0x00:
		// Undocumented NOPs
		case 0x08:
		case 0x10:
		case 0x18:
		case 0x20:
		case 0x28:
		case 0x30:
		case 0x38: break;

		// Undocumented RET
		case 0xd9: i8080_Ret(c); break;

		// Undocumented CALLs
		case 0xdd:
		case 0xed:
		case 0xfd: i8080_Call(c, Op16(c)); break;

		// Undocumented JMP
		case 0xcb: i8080_Jmp(c, Op16(c));  break;

		case 0x01: c->BC.w = Op16(c); break; // LXI B,  data16
		case 0x11: c->DE.w = Op16(c); break; // LXI D,  data16
		case 0x21: c->HL.w = Op16(c); break; // LXI H,  data16
		case 0x31: c->SP   = Op16(c); break; // LXI SP, data16

#if MEM_OLD
		case 0x02: c->memory[c->BC.w] = c->A; break; // STAX B
		case 0x12: c->memory[c->DE.w] = c->A; break; // STAX D
		case 0x0a: c->A = c->memory[c->BC.w]; break; // LDAX B
		case 0x1a: c->A = c->memory[c->DE.w]; break; // LDAX D
#else
		case 0x02: c->MemWrite(c->BC.w, c->A); break; // STAX B
		case 0x12: c->MemWrite(c->DE.w, c->A); break; // STAX D
		case 0x0a: c->A = c->MemRead(c->BC.w); break; // LDAX B
		case 0x1a: c->A = c->MemRead(c->DE.w); break; // LDAX D
#endif
		case 0x22: i8080_Shld(c, Op16(c)); break; // SHLD addr
		case 0x2a: i8080_Lhld(c, Op16(c)); break; // LHLD addr

#if MEM_OLD
		case 0x32: c->memory[Op16(c)] = c->A;  break; // STA addr
		case 0x3a: c->A = c->memory[Op16(c)];  break; // LDA addr
#else
		case 0x32: c->MemWrite(Op16(c), c->A);  break; // STA addr
		case 0x3a: c->A = c->MemRead(Op16(c));     break; // LDA addr
#endif
		case 0x04: i8080_Inr(c, &c->BC.h); break; // INR B
		case 0x0c: i8080_Inr(c, &c->BC.l); break; // INR C
		case 0x14: i8080_Inr(c, &c->DE.h); break; // INR D
		case 0x1c: i8080_Inr(c, &c->DE.l); break; // INR E
		case 0x24: i8080_Inr(c, &c->HL.h); break; // INR H
		case 0x2c: i8080_Inr(c, &c->HL.l); break; // INR L
		case 0x3c: i8080_Inr(c, &c->A);    break; // INR A
#if MEM_OLD
		// @Todo: Inr and Dcr need to return a value rather than modifying parameter directly.
		case 0x34: i8080_Inr(c, &(c->memory[c->HL.w])); break; // INR M
#else 
		case 0x34: i8080_Inr(c, &(c->memory[c->HL.w])); break; // INR M
#endif

		case 0x05: i8080_Dcr(c, &c->BC.h); break; // DCR B
		case 0x0d: i8080_Dcr(c, &c->BC.l); break; // DCR C
		case 0x15: i8080_Dcr(c, &c->DE.h); break; // DCR D
		case 0x1d: i8080_Dcr(c, &c->DE.l); break; // DCR E
		case 0x25: i8080_Dcr(c, &c->HL.h); break; // DCR H
		case 0x2d: i8080_Dcr(c, &c->HL.l); break; // DCR L
		case 0x3d: i8080_Dcr(c, &c->A);    break; // DCR A 
#if MEM_OLD
		case 0x35: i8080_Dcr(c, &(c->memory[c->HL.w])); break; // Dcr M
#else
		case 0x35: i8080_Dcr(c, &(c->memory[c->HL.w])); break; // Dcr M
#endif

		case 0x03: c->BC.w++; break; // INX B
		case 0x13: c->DE.w++; break; // INX D
		case 0x23: c->HL.w++; break; // INX H
		case 0x33: c->SP++;   break; // INX SP

		case 0x0b: c->BC.w--; break; // DCX B
		case 0x1b: c->DE.w--; break; // DCX D
		case 0x2b: c->HL.w--; break; // DCX H
		case 0x3b: c->SP--;   break; // DCX SP

		case 0x07: i8080_Rlc(c); break; // RLC
		case 0x0f: i8080_Rrc(c); break; // RRC
		case 0x17: i8080_Ral(c); break; // RAL
		case 0x1f: i8080_Rar(c); break; // RAR

		case 0x09: i8080_Dad(c, c->BC.w); break; // DAD B
		case 0x19: i8080_Dad(c, c->DE.w); break; // DAD D
		case 0x29: i8080_Dad(c, c->HL.w); break; // DAD H
		case 0x39: i8080_Dad(c, c->SP);   break; // DAD SP

		case 0xdb: c->A = c->PortRead(Op8(c)); break;  // IN  data8
		case 0xd3: c->PortWrite(Op8(c), c->A); break;  // OUT data8

		case 0x2f: c->A = ~c->A; 		     break; // CMA
		case 0x3f: c->flag_cy = !c->flag_cy; break; // CMC 
		case 0x37: c->flag_cy = 1; 		     break; // STC

		case 0x27: i8080_Daa(c); break; // DAA

		// MOV B, reg8
		case 0x40: c->BC.h = c->BC.h; break; 
		case 0x41: c->BC.h = c->BC.l; break; 
		case 0x42: c->BC.h = c->DE.h; break; 
		case 0x43: c->BC.h = c->DE.l; break; 
		case 0x44: c->BC.h = c->HL.h; break; 
		case 0x45: c->BC.h = c->HL.l; break; 
		case 0x47: c->BC.h = c->A; 	  break; 
#if MEM_OLD
		case 0x46: c->BC.h = c->memory[c->HL.w]; break; 
#else 
		case 0x46: c->BC.h = c->MemRead(c->HL.w); break; 
#endif
		// MOV C, reg8
		case 0x48: c->BC.l = c->BC.h; break; 
		case 0x49: c->BC.l = c->BC.l; break; 
		case 0x4a: c->BC.l = c->DE.h; break; 
		case 0x4b: c->BC.l = c->DE.l; break;
		case 0x4c: c->BC.l = c->HL.h; break;
		case 0x4d: c->BC.l = c->HL.l; break;
		case 0x4f: c->BC.l = c->A; 	  break;
#if MEM_OLD
		case 0x4e: c->BC.l = c->memory[c->HL.w]; break;
#else
		case 0x4e: c->BC.l = c->MemRead(c->HL.w); break;
#endif
		// MOV D, reg8
		case 0x50: c->DE.h = c->BC.h; break;
		case 0x51: c->DE.h = c->BC.l; break;
		case 0x52: c->DE.h = c->DE.h; break;
		case 0x53: c->DE.h = c->DE.l; break;
		case 0x54: c->DE.h = c->HL.h; break;
		case 0x55: c->DE.h = c->HL.l; break;
		case 0x57: c->DE.h = c->A; 	  break;
#if MEM_OLD
		case 0x56: c->DE.h = c->memory[c->HL.w]; break;
#else
		case 0x56: c->DE.h = c->MemRead(c->HL.w); break;
#endif
		// MOV E, reg8
		case 0x58: c->DE.l = c->BC.h; break;
		case 0x59: c->DE.l = c->BC.l; break;
		case 0x5a: c->DE.l = c->DE.h; break;
		case 0x5b: c->DE.l = c->DE.l; break;
		case 0x5c: c->DE.l = c->HL.h; break;
		case 0x5d: c->DE.l = c->HL.l; break;
		case 0x5f: c->DE.l = c->A; 	  break;
#if MEM_OLD
		case 0x5e: c->DE.l = c->memory[c->HL.w]; break;
#else
		case 0x5e: c->DE.l = c->MemRead(c->HL.w); break;
#endif
		// MOV H, reg8
		case 0x60: c->HL.h = c->BC.h; break;
		case 0x61: c->HL.h = c->BC.l; break;
		case 0x62: c->HL.h = c->DE.h; break;
		case 0x63: c->HL.h = c->DE.l; break;
		case 0x64: c->HL.h = c->HL.h; break;
		case 0x65: c->HL.h = c->HL.l; break;
		case 0x67: c->HL.h = c->A; 	  break;
#if MEM_OLD
		case 0x66: c->HL.h = c->memory[c->HL.w]; break;
#else
		case 0x66: c->HL.h = c->MemRead(c->HL.w); break;
#endif
		// MOV L, reg8
		case 0x68: c->HL.l = c->BC.h; break;
		case 0x69: c->HL.l = c->BC.l; break;
		case 0x6a: c->HL.l = c->DE.h; break;
		case 0x6b: c->HL.l = c->DE.l; break;
		case 0x6c: c->HL.l = c->HL.h; break;
		case 0x6d: c->HL.l = c->HL.l; break;
		case 0x6f: c->HL.l = c->A; 	  break;
#if MEM_OLD
		case 0x6e: c->HL.l = c->memory[c->HL.w]; break;
		// MOV M, reg8
		case 0x70: c->memory[c->HL.w] = c->BC.h; break;
		case 0x71: c->memory[c->HL.w] = c->BC.l; break;
		case 0x72: c->memory[c->HL.w] = c->DE.h; break;
		case 0x73: c->memory[c->HL.w] = c->DE.l; break;
		case 0x74: c->memory[c->HL.w] = c->HL.h; break;
		case 0x75: c->memory[c->HL.w] = c->HL.l; break;
		case 0x77: c->memory[c->HL.w] = c->A; 	 break;
#else
		case 0x6e: c->HL.l = c->MemRead(c->HL.w); break;
		// MOV M, reg8
		case 0x70: c->MemWrite(c->HL.w, c->BC.h); break;
		case 0x71: c->MemWrite(c->HL.w, c->BC.l); break;
		case 0x72: c->MemWrite(c->HL.w, c->DE.h); break;
		case 0x73: c->MemWrite(c->HL.w, c->DE.l); break;
		case 0x74: c->MemWrite(c->HL.w, c->HL.h); break;
		case 0x75: c->MemWrite(c->HL.w, c->HL.l); break;
		case 0x77: c->MemWrite(c->HL.w, c->A); 	  break;
#endif
		// MOV A, reg8
		case 0x78: c->A = c->BC.h; break;
		case 0x79: c->A = c->BC.l; break;
		case 0x7a: c->A = c->DE.h; break;
		case 0x7b: c->A = c->DE.l; break;
		case 0x7c: c->A = c->HL.h; break;
		case 0x7d: c->A = c->HL.l; break;
		case 0x7f: c->A = c->A;    break;
#if MEM_OLD
		case 0x7e: c->A = c->memory[c->HL.w]; break;
#else 
		case 0x7e: c->A = c->MemRead(c->HL.w); break;
#endif

		// MVI reg8, data8
		case 0x06: c->BC.h = Op8(c); break; 
		case 0x0e: c->BC.l = Op8(c); break;
		case 0x16: c->DE.h = Op8(c); break;
		case 0x1e: c->DE.l = Op8(c); break;
		case 0x26: c->HL.h = Op8(c); break;
		case 0x2e: c->HL.l = Op8(c); break;
		case 0x3e: c->A    = Op8(c); break;
#if MEM_OLD
		case 0x36: c->memory[c->HL.w] = Op8(c); break; 
#else 
		case 0x36: c->MemWrite(c->HL.w, Op8(c)); break; 
#endif
		// ADD reg8
		case 0x80: i8080_Add(c, c->BC.h, 0); break;
		case 0x81: i8080_Add(c, c->BC.l, 0); break;
		case 0x82: i8080_Add(c, c->DE.h, 0); break;
		case 0x83: i8080_Add(c, c->DE.l, 0); break;
		case 0x84: i8080_Add(c, c->HL.h, 0); break;
		case 0x85: i8080_Add(c, c->HL.l, 0); break;
		case 0x87: i8080_Add(c, c->A, 0); 	 break;
#if MEM_OLD
		case 0x86: i8080_Add(c, c->memory[c->HL.w], 0); break;
#else
		case 0x86: i8080_Add(c, c->MemRead(c->HL.w), 0); break;
#endif
		// ADI data8
		case 0xc6: i8080_Add(c, Op8(c), 0); break; 

		// ADC reg8
		case 0x88: i8080_Add(c, c->BC.h, c->flag_cy); break;
		case 0x89: i8080_Add(c, c->BC.l, c->flag_cy); break;
		case 0x8a: i8080_Add(c, c->DE.h, c->flag_cy); break; 
		case 0x8b: i8080_Add(c, c->DE.l, c->flag_cy); break;
		case 0x8c: i8080_Add(c, c->HL.h, c->flag_cy); break;
		case 0x8d: i8080_Add(c, c->HL.l, c->flag_cy); break;
		case 0x8f: i8080_Add(c, c->A, c->flag_cy);    break;
#if MEM_OLD
		case 0x8e: i8080_Add(c, c->memory[c->HL.w], c->flag_cy); break;
#else
		case 0x8e: i8080_Add(c, c->MemRead(c->HL.w), c->flag_cy); break;
#endif
		// ACI data8
		case 0xce: i8080_Add(c, Op8(c), c->flag_cy); break; 

		// SUB reg8
		case 0x90: i8080_Sub(c, c->BC.h, 0); break;
		case 0x91: i8080_Sub(c, c->BC.l, 0); break;
		case 0x92: i8080_Sub(c, c->DE.h, 0); break;
		case 0x93: i8080_Sub(c, c->DE.l, 0); break;
		case 0x94: i8080_Sub(c, c->HL.h, 0); break;
		case 0x95: i8080_Sub(c, c->HL.l, 0); break;
		case 0x97: i8080_Sub(c, c->A, 0); break;
#if MEM_OLD
		case 0x96: 
			i8080_Sub(c, c->memory[c->HL.w], 0);  break;
#else
		case 0x96: 
			i8080_Sub(c, c->MemRead(c->HL.w), 0);  break;
#endif
		// SUI data8
		case 0xd6: i8080_Sub(c, Op8(c), 0);  break; 

		// SBB reg8
		case 0x98: i8080_Sub(c, c->BC.h, c->flag_cy); break;
		case 0x99: i8080_Sub(c, c->BC.l, c->flag_cy); break;
		case 0x9a: i8080_Sub(c, c->DE.h, c->flag_cy); break;
		case 0x9b: i8080_Sub(c, c->DE.l, c->flag_cy); break;
		case 0x9c: i8080_Sub(c, c->HL.h, c->flag_cy); break;
		case 0x9d: i8080_Sub(c, c->HL.l, c->flag_cy); break;
		case 0x9f: i8080_Sub(c, c->A, c->flag_cy); 	  break;
#if MEM_OLD
		case 0x9e: 
			i8080_Sub(c, c->memory[c->HL.w], c->flag_cy);  break;
#else 
		case 0x9e: 
			i8080_Sub(c, c->MemRead(c->HL.w), c->flag_cy);  break;
#endif
		// SBI data8
		case 0xde: i8080_Sub(c, Op8(c), c->flag_cy); break; 

		// ANA reg8
		case 0xa0: i8080_And(c, c->BC.h); break; 
		case 0xa1: i8080_And(c, c->BC.l); break; 
		case 0xa2: i8080_And(c, c->DE.h); break;  
		case 0xa3: i8080_And(c, c->DE.l); break; 
		case 0xa4: i8080_And(c, c->HL.h); break; 
		case 0xa5: i8080_And(c, c->HL.l); break; 
		case 0xa7: i8080_And(c, c->A); 	  break;  
#if MEM_OLD
		case 0xa6: 							  
			i8080_And(c, c->memory[c->HL.w]);  break; 
#else
		case 0xa6: 							  
			i8080_And(c, c->MemRead(c->HL.w));  break; 
#endif
		// ANI data8
		case 0xe6: i8080_And(c, Op8(c)); break; 

		// XRA reg8
		case 0xa8: i8080_Xor(c, c->BC.h); break;
		case 0xa9: i8080_Xor(c, c->BC.l); break;
		case 0xaa: i8080_Xor(c, c->DE.h); break;
		case 0xab: i8080_Xor(c, c->DE.l); break;
		case 0xac: i8080_Xor(c, c->HL.h); break;
		case 0xad: i8080_Xor(c, c->HL.l); break;
		case 0xaf: i8080_Xor(c, c->A); 	  break;
#if MEM_OLD
		case 0xae: 
			i8080_Xor(c, c->memory[c->HL.w]);  break;
#else
		case 0xae: 
			i8080_Xor(c, c->MemRead(c->HL.w));  break;
#endif
		// XRI data8
		case 0xee: i8080_Xor(c, Op8(c)); break; 

		// ORA reg8
		case 0xb0: i8080_Or(c, c->BC.h); break;
		case 0xb1: i8080_Or(c, c->BC.l); break;
		case 0xb2: i8080_Or(c, c->DE.h); break;
		case 0xb3: i8080_Or(c, c->DE.l); break;
		case 0xb4: i8080_Or(c, c->HL.h); break;
		case 0xb5: i8080_Or(c, c->HL.l); break;
		case 0xb7: i8080_Or(c, c->A); 	 break;
#if MEM_OLD
		case 0xb6: 
			i8080_Or(c, c->memory[c->HL.w]);  break; 
#else 
		case 0xb6: 
			i8080_Or(c, c->MemRead(c->HL.w));  break; 
#endif
		// ORI data8
		case 0xf6: i8080_Or(c,  Op8(c)); break; 

		// CMP reg8 
		case 0xb8: i8080_Cmp(c, c->BC.h); break;
		case 0xb9: i8080_Cmp(c, c->BC.l); break;
		case 0xba: i8080_Cmp(c, c->DE.h); break;
		case 0xbb: i8080_Cmp(c, c->DE.l); break;
		case 0xbc: i8080_Cmp(c, c->HL.h); break;
		case 0xbd: i8080_Cmp(c, c->HL.l); break;
		case 0xbf: i8080_Cmp(c, c->A); 	  break;
#if MEM_OLD
		case 0xbe: i8080_Cmp(c, c->memory[c->HL.w]); break;
#else
		case 0xbe: i8080_Cmp(c, c->MemRead(c->HL.w)); break;
#endif
		// CPI data8
		case 0xfe: i8080_Cmp(c, Op8(c)); break; 

		case 0xc5: i8080_StackPush(c, c->BC.w);  break; // PUSH B
		case 0xd5: i8080_StackPush(c, c->DE.w);  break; // PUSH D
		case 0xe5: i8080_StackPush(c, c->HL.w);  break; // PUSH H
		case 0xf5: i8080_PushPSW(c); 			 break; // PUSH PSW

		case 0xc1: c->BC.w = i8080_StackPop(c);  break; // POP B
		case 0xd1: c->DE.w = i8080_StackPop(c);  break; // POP D
		case 0xe1: c->HL.w = i8080_StackPop(c);  break; // POP H
		case 0xf1: i8080_PopPSW(c); 			 break; // POP PSW

		case 0xc3: i8080_Jmp(c, Op16(c)); 						 	  break; // JMP addr
		case 0xc2: i8080_JmpCond(c, Op16(c), i8080_FlagZ(c) == 0); break; // JNZ addr
		case 0xca: i8080_JmpCond(c, Op16(c), i8080_FlagZ(c) == 1); break; // JZ  addr
		case 0xd2: i8080_JmpCond(c, Op16(c), c->flag_cy == 0); 		  break; // JNC addr
		case 0xda: i8080_JmpCond(c, Op16(c), c->flag_cy == 1); 		  break; // JC  addr
		case 0xe2: i8080_JmpCond(c, Op16(c), i8080_FlagP(c) == 0); break; // JPO addr
		case 0xea: i8080_JmpCond(c, Op16(c), i8080_FlagP(c) == 1); break; // JPE addr
		case 0xf2: i8080_JmpCond(c, Op16(c), i8080_FlagS(c) == 0); break; // JP  addr
		case 0xfa: i8080_JmpCond(c, Op16(c), i8080_FlagS(c) == 1); break; // JM  addr

		case 0xcd: i8080_Call(c, Op16(c)); 						       break; // CALL
		case 0xc4: i8080_CallCond(c, Op16(c), i8080_FlagZ(c) == 0); break; // CNZ
		case 0xcc: i8080_CallCond(c, Op16(c), i8080_FlagZ(c) == 1); break; // CZ
		case 0xd4: i8080_CallCond(c, Op16(c), c->flag_cy == 0); 	   break; // CNC
		case 0xdc: i8080_CallCond(c, Op16(c), c->flag_cy == 1); 	   break; // CC
		case 0xe4: i8080_CallCond(c, Op16(c), i8080_FlagP(c) == 0); break; // CPO
		case 0xec: i8080_CallCond(c, Op16(c), i8080_FlagP(c) == 1); break; // CPE
		case 0xf4: i8080_CallCond(c, Op16(c), i8080_FlagS(c) == 0); break; // CP
		case 0xfc: i8080_CallCond(c, Op16(c), i8080_FlagS(c) == 1); break; // CM

		case 0xc9: i8080_Ret(c); 						     break; // RET
		case 0xc0: i8080_RetCond(c, i8080_FlagZ(c) == 0); break; // RNZ
		case 0xc8: i8080_RetCond(c, i8080_FlagZ(c) == 1); break; // RZ
		case 0xd0: i8080_RetCond(c, c->flag_cy == 0); 		 break; // RNC
		case 0xd8: i8080_RetCond(c, c->flag_cy == 1); 		 break; // RC
		case 0xe0: i8080_RetCond(c, i8080_FlagP(c) == 0); break; // RPO
		case 0xe8: i8080_RetCond(c, i8080_FlagP(c) == 1); break; // RPE
		case 0xf0: i8080_RetCond(c, i8080_FlagS(c) == 0); break; // RP
		case 0xf8: i8080_RetCond(c, i8080_FlagS(c) == 1); break; // RM

		case 0xf3: c->interrupt_enabled = 0; break; // DI
		case 0xfb: c->interrupt_enabled = 1; break; // EI
		case 0x76: c->halted = 1; 			 break; // HLT

		case 0xc7: i8080_Call(c, 0); break; // RST 0
		case 0xcf: i8080_Call(c, 1); break; // RST 1
		case 0xd7: i8080_Call(c, 2); break; // RST 2
		case 0xdf: i8080_Call(c, 3); break; // RST 3
		case 0xe7: i8080_Call(c, 4); break; // RST 4
		case 0xef: i8080_Call(c, 5); break; // RST 5
		case 0xf7: i8080_Call(c, 6); break; // RST 6
		case 0xff: i8080_Call(c, 7); break; // RST 7

		case 0xe3: i8080_Xthl(c); break; // XTHL
		case 0xeb: i8080_Xchg(c); break; // XCHG

		case 0xf9: c->SP = c->HL.w; break; // SPHL
		case 0xe9: c->PC = c->HL.w; break; // PCHL

		default: fprintf(stderr, "--- UNKNOWN OPCODE (%02x) ---\n", opcode);
	}
}

void i8080_Interrupt(i8080* c, u8 opcode) {
	c->interrupt_instr = opcode; 
	c->interrupt_pending = 1; 
}

void i8080_PrintInstruction(i8080* c, u16 addr, FILE* output) {
	u16 pc, operand, bytes_to_read;
	u8  opcode;
	u8* memory;

	pc = addr; 

	memory = c->memory;
	opcode = memory[pc];

	DisassemblyInfo entry = disass_table[opcode];

	const char* mneumonic = entry.mneumonic;
	bytes_to_read = entry.bytes_to_read;

	switch (bytes_to_read) {
		case 0: {
			fprintf(output, "%04x:\t%s\n", pc, mneumonic);
		} break;
		case 1: {
			operand = memory[pc + 1]; 
			fprintf(output, "%04x:\t%s%04x\n", pc, mneumonic, operand);
		} break;
		case 2: {
			operand = Pair(memory[pc + 2], memory[pc + 1]); 
			fprintf(output, "%04x:\t%s%04x\n", pc, mneumonic, operand);
		} break;
		default: fputs("--- Unable to print unknown instruction ---", stderr);
	}
}

void i8080_Init(i8080* c) {
	memset(c, 0, sizeof(i8080));

	u32 Z, P, S;

	// Create a table of precalculated flags: zero, sign, parity.
	// Z, P, and S flags are stored in format 00000ZPS for now.
	for (int i = 0; i < 256; ++i) 
	{
		Z = (!i ? 1 : 0); 
		P = (Parity(i) ? 1 : 0);
		S = (i & (1 << 7) ? 1 : 0);

		ZPS_table[i] = (Z << 2) | (P << 1) | (S << 0);
	}
}

void i8080_PrintDebugInfo(i8080* c, FILE* stream) {
	u32 Z, P, S, HL, M; 
	i8080_GetZPS(c, &Z, &P, &S);

	HL = Pair(c->HL.h, c->HL.l); 
	M  = c->memory[HL]; 

#if 0
	fprintf(stream, "Program counter:\t\t%04x\n", c->PC);
	fprintf(stream, "Current Instruction:\t\t");
	i8080_PrintInstruction(c, c->PC, stream);
	fprintf(stream, "Instructions Executed:\t\t%d\n", c->instr_count);

	fprintf(stream, "Stack pointer:\t\t\t%04x [%02x]\n", c->SP, Pair(c->memory[c->SP + 1], c->memory[c->SP]));

	fprintf(stream, "Memory immediate:\t\t%02x\n", M);
	fprintf(stream, "Registers (B/C/D/E/H/L/A):\t%02x %02x %02x %02x %02x %02x %02x\n", 
		c->BC.h, c->BC.l, c->DE.h, c->DE.l, c->HL.h, c->HL.l, c->A);
#if 0
	fprintf(stream, "Flags (Z/P/S/C/AC):\t\t%02x %02x %02x %02x %02x\n", 
		Z, P, S, c->flag_cy, c->flag_ac);
#endif
#endif
	i8080_GetZPS(c, &Z, &P, &S); 
	u8 flags = (S << 7) | (Z << 6) | (c->flag_ac << 4) | 
		(P << 2) | (1 << 1) | (c->flag_cy);

	u16 PSW = Pair(c->A, flags);
	//fprintf(stream, "AF: %02x\n", PSW);

	/*
	fprintf(stream, "Cycles:\t\t\t\t%d\n", c->cycle_count);
	putchar('\n');
	*/

	fprintf(stream, "PC: %04X, AF: %04X, BC: %04X, DE: %04X, HL: %04X, SP: %04X, CYC: %lu\t(%02X %02X %02X %02X)\n",
		c->PC, PSW, Pair(c->BC.h, c->BC.l), Pair(c->DE.h, c->DE.l), Pair(c->HL.h, c->HL.l), c->SP, c->cycle_count, 
		c->memory[c->PC], c->memory[c->PC + 1], c->memory[c->PC + 2], c->memory[c->PC + 3]);
	//i8080_PrintInstruction(c, c->PC, stream);
}


void i8080_StackPush(i8080* c, u16 data) {
	c->SP -= 2;
#if MEM_OLD
	c->memory[c->SP + 1] = WordHiByte(data);
	c->memory[c->SP] 	 = WordLoByte(data);
#else
	c->MemWrite(c->SP + 1, WordHiByte(data));
	c->MemWrite(c->SP,     WordLoByte(data));
#endif
}

u16 i8080_StackPop(i8080* c) {
#if MEM_OLD
	u16 data = Pair(c->memory[c->SP + 1], c->memory[c->SP]);
#else
	u16 data = Pair(c->MemRead(c->SP + 1), c->MemRead(c->SP));
#endif
	c->SP += 2;
	return data; 
}

void i8080_Shld(i8080* c, u16 addr) {
#if MEM_OLD
	c->memory[addr + 1] = c->HL.h;
	c->memory[addr] 	= c->HL.l;
#else 
	c->MemWrite(addr + 1, c->HL.h);
	c->MemWrite(addr, c->HL.l);
#endif
}
void i8080_Lhld(i8080* c, u16 addr) {
#if MEM_OLD
	c->HL.h = c->memory[addr + 1]; 
	c->HL.l = c->memory[addr];
#else 
	c->HL.h = c->MemRead(addr + 1);
	c->HL.l = c->MemRead(addr);
#endif
}

void i8080_Inr(i8080* c, u8* reg) {
	(*reg)++;

	c->flag_ac = ((*reg & 0xF) == 0);
	i8080_SetZPS(c, *reg);
}

void i8080_Dcr(i8080* c, u8* reg) {
	(*reg)--;

	c->flag_ac = !((*reg & 0xF) == 0xF);
	i8080_SetZPS(c, *reg);
}

// @Todo: Get rid of this function. 
void i8080_ADI(i8080* c, u8 imm) {
	u16 result = c->A + imm; 

	c->flag_cy = (result & (1 << 8)) != 0;
	c->flag_ac = ((result ^ c->A ^ imm) & (1 << 4)) != 0;
	i8080_SetZPS(c, result & 0xFF);

	c->A = result & 0xFF; 
}
// @Todo: Get rid of this function.
void i8080_ACI(i8080* c, u8 imm) {
	u16 result = c->A + imm + c->flag_cy;

	c->flag_cy = (result & (1 << 8)) != 0;
	c->flag_ac = ((result ^ c->A ^ imm) & (1 << 4)) != 0;
	i8080_SetZPS(c, result & 0xFF);

	c->A = result & 0xFF; 
}

// @Todo: Capitalization?
void i8080_RST(i8080* c, int n) {
	i8080_StackPush(c, c->PC);
	i8080_Jmp(c, n << 3);
}

// @Note: Shifting unsigned values in C does not *rotate* by default.
// The bitwise ORing in these functions achieves this. 

void i8080_Rlc(i8080* c) {
	c->flag_cy = (c->A & (1 << 7)) != 0;
	c->A = (c->A << 1) | c->flag_cy;
}
void i8080_Rrc(i8080* c) {
	c->flag_cy = c->A & 1;
	c->A = (c->A >> 1) | (c->flag_cy << 7); 
}
void i8080_Ral(i8080* c) {
	u8 carry = c->flag_cy; 
	c->flag_cy = (c->A & (1 << 7)) != 0;
	c->A = (c->A << 1) | carry; 
}
void i8080_Rar(i8080* c) {
	u8 carry = c->flag_cy; 
	c->flag_cy = c->A & 1;
	c->A = (c->A >> 1) | (carry << 7);
}

void i8080_Dad(i8080* c, u16 reg) {
	u32 result = reg + c->HL.w; 

	c->flag_cy = (result & (1 << 16)) != 0;
	c->HL.w = result & 0xFFFF;
}

// @Note: See p22 of i8080 Programmer's Manual for PSW details
void i8080_PushPSW(i8080* c) {
	u32 Z, P, S, flags;
	u16 PSW;

	i8080_GetZPS(c, &Z, &P, &S); 
	flags = (S << 7) | (Z << 6) | (c->flag_ac << 4) | 
		(P << 2) | (1 << 1) | (c->flag_cy);

	PSW = Pair(c->A, flags);

	i8080_StackPush(c, PSW);
}

void i8080_PopPSW(i8080* c) {
	u16 PSW;
	u8  flags, Z, P, S;

	PSW = i8080_StackPop(c);

	c->A  = WordHiByte(PSW);
	flags = WordLoByte(PSW);

	// flags bits: 
	// 7	6	5	4	3	2	1	0
	// S	Z	0   AC	0	P	1	C

	c->flag_cy = (flags >> 0) & 1;
	c->flag_ac = (flags >> 4) & 1;
	Z 		   = (flags >> 6) & 1;
	P 		   = (flags >> 2) & 1; 
	S 		   = (flags >> 7) & 1;

	c->flag_zps = (Z << 2) | (P << 1) | (S << 0);
}

void i8080_Daa(i8080* c) {
	u8 a_lo = c->A & 0x0F; 
	u8 a_hi = c->A >> 4; 

	u8  add = 0; 
	u32 carry_temp = 0;

	if (a_lo > 9 || c->flag_ac) add = 6;

	if (a_hi > 9 || (a_hi >= 9 && a_lo > 9) || c->flag_cy) {
		add |= (6 << 4); 
		carry_temp = 1;
	}
	i8080_ADI(c, add);
	c->flag_cy = carry_temp;
}

void i8080_Add(i8080* c, u8 value, u32 carry) {
	u16 result = c->A + value + carry;

	c->flag_cy = (result & (1 << 8)) != 0;
	c->flag_ac = ((result ^ c->A ^ value) & (1 << 4)) != 0;
	i8080_SetZPS(c, result & 0xFF);

	c->A = result & 0xFF; 
}

void i8080_Sub(i8080* c, u8 value, u32 carry) {
	u16 result = c->A - value - carry;

	c->flag_cy = (result & (1 << 8)) != 0;
	c->flag_ac = !((result ^ c->A ^ value) & (1 << 4));
	i8080_SetZPS(c, result & 0xFF);

	c->A = result & 0xFF; 
}

void i8080_And(i8080* c, u8 value) {
	u8 result = c->A & value;

	c->flag_cy = 0;
	c->flag_ac = ((c->A | value) & (1 << 3)) != 0;
	i8080_SetZPS(c, result);

	c->A = result;
}

void i8080_Xor(i8080* c, u8 value) {
	c->A ^= value; 

	c->flag_cy = 0;
	c->flag_ac = 0;
	i8080_SetZPS(c, c->A);
}

void i8080_Or(i8080* c, u8 value) {
	c->A |= value;

	c->flag_cy = 0;
	c->flag_ac = 0;
	i8080_SetZPS(c, c->A);
}

void i8080_Cmp(i8080* c, u8 value) {
	u16 result = c->A - value; 

	c->flag_cy = (result & (1 << 8)) != 0;
	c->flag_ac = !((result ^ c->A ^ value) & (1 << 4));
	i8080_SetZPS(c, result & 0xFF);
}

void i8080_Xthl(i8080* c) {
	u8 H, L;

	H = c->HL.h;
	L = c->HL.l;

#if MEM_OLD
	c->HL.h = c->memory[c->SP + 1];
	c->HL.l = c->memory[c->SP];
#else 
	c->HL.h = c->MemRead(c->SP + 1);
	c->HL.l = c->MemRead(c->SP);
#endif

#if MEM_OLD
	c->memory[c->SP + 1] = H;
	c->memory[c->SP] 	 = L;
#else 
	c->MemWrite(c->SP + 1, H);
	c->MemWrite(c->SP, L);
#endif
}

void i8080_Xchg(i8080* c) {
	u8 H, L;
	
	H = c->HL.h;
	L = c->HL.l;

	c->HL.h = c->DE.h; 
	c->HL.l = c->DE.l;

	c->DE.h = H;
	c->DE.l = L;
}

void i8080_Jmp(i8080* c, u16 addr) {
	c->PC = addr; 
}

void i8080_JmpCond(i8080* c, u16 addr, bool condition) {
	if (condition) i8080_Jmp(c, addr);
}

void i8080_Call(i8080* c, u16 addr) {
	i8080_StackPush(c, c->PC);
	i8080_Jmp(c, addr);
}

void i8080_CallCond(i8080* c, u16 addr, bool condition) {
	if (condition) { 
		i8080_Call(c, addr); 
		c->cycle_count += 6;
	}
}

void i8080_Ret(i8080* c) {
	c->PC = i8080_StackPop(c);
}

void i8080_RetCond(i8080* c, bool condition) {
	if (condition) {	
		i8080_Ret(c);
		c->cycle_count += 6;
	}
}

u8 Op8(i8080* c) {
#if MEM_OLD
	return c->memory[c->PC++]; 
#else 
	return c->MemRead(c->PC++); 
#endif 
}

u16 Op16(i8080* c) {
	u8 operand_h, operand_l; 

#if MEM_OLD
	operand_h = c->memory[c->PC + 1];
	operand_l = c->memory[c->PC];
#else 
	operand_h = c->MemRead(c->PC + 1);
	operand_l = c->MemRead(c->PC);
#endif

	c->PC += 2;

	return Pair(operand_h, operand_l);
}

int Parity(u8 byte) {
	int bits_set = 0;

	for (u8 i = 0; i < 8; ++i) {
		if (byte & (1 << i)) bits_set++;
	}
	// Return 1 if parity is even, 0 if odd
	return (bits_set % 2 == 0);
}

u32 i8080_FlagZ(i8080* c) {
	return (c->flag_zps >> 2) & 1;
}
u32 i8080_FlagP(i8080* c) {
	return (c->flag_zps >> 1) & 1;
}
u32 i8080_FlagS(i8080* c) {
	return (c->flag_zps >> 0) & 1;
}

void i8080_GetZPS(i8080* c, u32* z, u32* p, u32* s) {
	*z = i8080_FlagZ(c);
	*p = i8080_FlagP(c);
	*s = i8080_FlagS(c);
}

void i8080_SetZPS(i8080* c, u8 value) {
	c->flag_zps = ZPS_table[value];
}
