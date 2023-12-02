/*
 * LC4.c: Defines simulator functions for executing instructions
 */

#include "LC4.h"
#include <stdio.h>

#define INSN_OP(I) ((I) >> 12)						// Extract bits [15:12] (opcode)
#define INSN_11_9(I) (((I) >> 9) & 0x7)		// Extract bits [11:9] (destReg)
#define INSN_IMM9(I) ((I) & 0x1FF)				// Extract IMM9
#define INSN_IMM5(I) ((I) & 0x1F)					// Extract IMM5
#define INSN_9_7(I) (((I) >> 7) & 0x7)		// Extract bits [9:7]
#define INSN_8_6(I) (((I) >> 6) & 0x7)		// Extract bits [8:6]
#define INSN_5_3(I) (((I) >> 3) & 0x7)		// Extract bits [5:3]
#define INSN_5(I) (((I) >> 5) & 0x1)			// Extract bit 5
#define INSN_4(I) (((I) >> 4) & 0x1)			// Extract bit 4
#define INSN_6(I) (((I) >> 6) & 0x1)			// Extract bit 4
#define INSN_8(I) (((I) >> 8) & 0x1)			// Extract bit 4
#define INSN_10(I) (((I) >> 10) & 0x1)			// Extract bit 4
#define INSN_8_7(I) (((I) >> 7) & 0x3)		// Extract bits [8:7]
#define INSN_2_0(I) ((I) & 0x7)						// Extract bits [2:0]
#define INSN_IMM7(I) ((I) & 0x7F)					// Extract IMM7
#define INSN_IMM11(I) ((I) & 0x7FF)				// Extract IMM11
#define INSN_11(I) (((I) >> 11) & 0x1)		// Extract bit 11
#define INSN_IMM6(I) ((I) & 0x3F)					// Extract IMM6
#define INSN_5_4(I) (((I) >> 4) & 0x3)		// Extract bits [5:4]
#define INSN_IMM8(I) ((I) & 0xFF)					// Extract INSN_IMM8
#define INSN_8(I) (((I) >> 8) & 0x1)			// Extract bit 8
#define INSN_IMM4(I) ((I) & 0xF)					// Extract IMM4
#define INSN_15_9(I) (((I) >> 9) & 0x7F)	// Extract bits [15:9] (NOP)
#define INSN_15(I) (((I) >> 15) & 0x1)		// Extract bit 15
#define PSR_N(I) (((I) >> 2) & 0x1)
#define PSR_Z(I) (((I) >> 1) & 0x1)
#define PSR_P(I) ((I) & 0x1)
#define PSR_PRIV(I) (((I) >> 15) & 0x1)

#define SEXT_IMM5(I) (INSN_4(I) ? (INSN_IMM5(I) | 0xFFE0) : (INSN_IMM5(I)))
#define SEXT_IMM6(I) (INSN_5(I) ? (INSN_IMM6(I) | 0xFFC0) : (INSN_IMM6(I)))
#define SEXT_IMM7(I) (INSN_6(I) ? (INSN_IMM7(I) | 0xFF80) : (INSN_IMM7(I)))
#define SEXT_IMM9(I) (INSN_8(I) ? (INSN_IMM9(I) | 0xFE00) : (INSN_IMM9(I)))
#define SEXT_IMM11(I) (INSN_10(I) ? (INSN_IMM11(I) | 0xF800) : (INSN_IMM11(I)))

void printBinary(FILE* output, unsigned short int value);

/*
 * Reset the machine state as Pennsim would do
 */
void Reset(MachineState* CPU)
{
	CPU->PC = 0x8200;
	CPU->PSR = 0x8002;
	for (int i=0; i<8; i++) {
		CPU->R[i] = 0;
	}
}


/*
 * Clear all of the control signals (set to 0)
 */
void ClearSignals(MachineState* CPU)
{
	CPU->rsMux_CTL = 0;
	CPU->rtMux_CTL = 0;
	CPU->rdMux_CTL = 0;
	CPU->regFile_WE = 0;
	CPU->NZP_WE = 0;
	CPU->DATA_WE = 0;
}


/*
 * This function should write out the current state of the CPU to the file output.
 */
void WriteOut(MachineState* CPU, FILE* output)
{
	short int destReg;
	short int regInputVal;
	short int NZPVal;
	short int dmemAddr;
	short int dmemValue;
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction
	unsigned short int opcode = INSN_OP(currentInstr);

	if (CPU->regFile_WE) {
		destReg = CPU->rdMux_CTL;
		regInputVal = CPU->regInputVal;
	} else {
		destReg = 0;
		regInputVal = 0;
	}

	if (CPU->NZP_WE) {
		NZPVal = CPU->NZPVal;
	} else {
		NZPVal = 0;
	}

	if (CPU->DATA_WE || (opcode == 0x6)) {
		dmemAddr = CPU->dmemAddr;
		dmemValue = CPU->dmemValue;
	} else {
		dmemAddr = 0;
		dmemValue = 0;
	}
	fprintf(output, "%04X ", CPU->PC);
	printBinary(output, CPU->memory[CPU->PC]);
	fprintf(output, " %01X %01X %04hX %01X %01X %01X %04hX %04hX\n",
		CPU->regFile_WE,
		destReg,
		regInputVal,
		CPU->NZP_WE,
		NZPVal,
		CPU->DATA_WE,
		dmemAddr,
		dmemValue
		);
}

void printBinary(FILE* output, unsigned short int value) {
	for (int i=15; i>=0; i--) {
		fprintf(output, "%d", (value >> i) & 1);
	}
}

/*
 * This function should execute one LC4 datapath cycle.
 */
int UpdateMachineState(MachineState* CPU, FILE* output)
{
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction
	unsigned short int opcode = INSN_OP(currentInstr);
	unsigned short int memoryLoc;

	// Throw error if current PC is in data section
	if (((CPU->PC >= 0x2000) && (CPU->PC <= 0x7FFF)) || ((CPU->PC >= 0xA000) && (CPU->PC <= 0xFFFF))) {
		printf("Error: Attempting to execute instruction in data section (user or OS).\n");
		return -1;
	}
	
	// Throw error if current PC is in OS code and PSR = 0
	if (((CPU->PC >= 0x8000) && (CPU->PC <= 0x9FFF)) && (PSR_PRIV(CPU->PSR) == 0)) {
		printf("Error: Attempting to execute instruction OS code w/o proper privilege.\n");
		return -1;
	}

	switch (opcode) {
		case 0x0:
			BranchOp(CPU, output);
			break;
		case 0x1:
			ArithmeticOp(CPU, output);
			break;
		case 0x2:
			ComparativeOp(CPU, output);
			break;
		case 0x4:
			JSROp(CPU, output);
			break;
		case 0x5:
			LogicalOp(CPU, output);
			break;
		case 0x6: // LDR
			memoryLoc = CPU->R[INSN_8_6(currentInstr)] + SEXT_IMM6(currentInstr);
			// Throw error if memory location is in program or OS program memory
			if ((memoryLoc <= 0x1FFF) || ((memoryLoc >= 0x8000) && (memoryLoc <= 0x9FFF))) {
				printf("Error: Attempted to load an instruction from program memory (user or OS).\n");
				return -1;
			}
			
			// Throw error if we are accessing from OS memory without proper privilege
			if (((memoryLoc >= 0xA000) && (memoryLoc <= 0xFFFF)) && (PSR_PRIV(CPU->PSR) == 0)) {
				printf("Error: Attempted to load an instruction from OS data without proper privilege.\n");
				return -1;
			}

			CPU->R[INSN_11_9(currentInstr)] = CPU->memory[memoryLoc];
			CPU->rdMux_CTL = INSN_11_9(currentInstr);
			CPU->dmemValue = CPU->memory[memoryLoc];
			CPU->dmemAddr = memoryLoc;
			CPU->regInputVal = CPU->memory[memoryLoc];
			CPU->regFile_WE = 1;
			CPU->NZP_WE = 1;
			CPU->DATA_WE = 0;
			SetNZP(CPU, CPU->memory[memoryLoc]);
			WriteOut(CPU, output);
			CPU->PC = CPU->PC + 1;
			break;
		case 0x7: // STR
			memoryLoc = CPU->R[INSN_8_6(currentInstr)] + SEXT_IMM6(currentInstr);

			//printf("PSR Privilege: %d\n", PSR_PRIV(CPU->PSR));
			if ((memoryLoc <= 0x1FFF) || ((memoryLoc >= 0x8000) && (memoryLoc <= 0x9FFF))) {
				printf("Error: Attempted to store an instruction to program memory (user or OS).\n");
				return -1;
			}
			
			// Throw error if we are accessing from OS memory without proper privilege
			if (((memoryLoc >= 0xA000) || (memoryLoc <= 0xFFFF)) && (PSR_PRIV(CPU->PSR) == 0)) {
				printf("Error: Attempted to store an instruction to OS data without proper privilege.\n");
				return -1;
			}
			
			CPU->memory[memoryLoc] = CPU->R[INSN_11_9(currentInstr)];
			CPU->dmemValue = CPU->memory[memoryLoc];
			CPU->dmemAddr = memoryLoc;
			CPU->regFile_WE = 0;
			CPU->NZP_WE = 0;
			CPU->DATA_WE = 1;
			WriteOut(CPU, output);
			CPU->PC = CPU->PC + 1;
			break;
		case 0x8: // RTI
			CPU->PSR = CPU->PSR & 0x7FFF;
			CPU->regFile_WE = 0;
			CPU->NZP_WE = 0;
			CPU->DATA_WE = 0;
			WriteOut(CPU, output);
			CPU->PC = CPU->R[7];
			break;
		case 0x9: // CONST
			CPU->R[INSN_11_9(currentInstr)] = SEXT_IMM9(currentInstr);
			CPU->regFile_WE = 1;
			CPU->regInputVal = SEXT_IMM9(currentInstr);
			CPU->NZP_WE = 1;
			CPU->DATA_WE = 0;
			CPU->rdMux_CTL = INSN_11_9(currentInstr);
			SetNZP(CPU, SEXT_IMM9(currentInstr));
			WriteOut(CPU, output);
			CPU->PC = CPU->PC + 1;
			break;
		case 0xA:
			ShiftModOp(CPU, output);
			break;
		case 0xC:
			JumpOp(CPU, output);
			break;
		case 0xD: // HICONST
			CPU->R[INSN_11_9(currentInstr)] = ((CPU->R[INSN_IMM9(currentInstr)] & 0xFF) | (INSN_IMM8(currentInstr) << 8));
			CPU->regFile_WE = 1;
			CPU->regInputVal = CPU->R[INSN_11_9(currentInstr)];
			CPU->NZP_WE = 1;
			CPU->DATA_WE = 0;
			CPU->rdMux_CTL = INSN_11_9(currentInstr);
			SetNZP(CPU, CPU->regInputVal);
			WriteOut(CPU, output);
			CPU->PC = CPU->PC + 1;
			break;
		case 0xF: // TRAP
			CPU->R[7] = CPU->PC + 1;
			CPU->regInputVal = CPU->PC + 1;
			CPU->rdMux_CTL = 7;
			CPU->PSR = 0x8000 | CPU->PSR;
			CPU->regFile_WE = 1;
			CPU->NZP_WE = 1;
			CPU->DATA_WE = 0;
			SetNZP(CPU, 1);
			WriteOut(CPU, output);
			CPU->PC = (0x8000 | (unsigned short int) INSN_IMM8(currentInstr));
			break;
		default:
			break;
	}

  return 0;
}



//////////////// PARSING HELPER FUNCTIONS ///////////////////////////

/*
 * Parses rest of branch operation and updates state of machine.
 */
void BranchOp(MachineState* CPU, FILE* output)
{
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction

	CPU->regFile_WE = 0;
	CPU->NZP_WE = 0;
	CPU->DATA_WE = 0;
	WriteOut(CPU, output);

	
	switch (INSN_11_9(currentInstr)) {
		case 0x0: // NOP
			CPU->PC = CPU->PC + 1;
			break;
		case 0x1: // BRp
			if (PSR_P(CPU->PSR)) {CPU->PC = CPU->PC + 1 + SEXT_IMM9(currentInstr);}
			else {CPU->PC = CPU->PC + 1;}
			break;
		case 0x2: // BRz
			if (PSR_Z(CPU->PSR)) {CPU->PC = CPU->PC + 1 + SEXT_IMM9(currentInstr);}
			else {CPU->PC = CPU->PC + 1;}
			break;
		case 0x3: // BRzp
			if (PSR_Z(CPU->PSR) | PSR_P(CPU->PSR)) {CPU->PC = CPU->PC + 1 + SEXT_IMM9(currentInstr);}
			else {CPU->PC = CPU->PC + 1;}
			break;
		case 0x4: // BRn
			if (PSR_N(CPU->PSR)) {CPU->PC = CPU->PC + 1 + SEXT_IMM9(currentInstr);}
			else {CPU->PC = CPU->PC + 1;}
			break;
		case 0x5: // BRnp
		//printf("BRnp NZP: %d%d%d", PSR_N(CPU->PSR), PSR_Z(CPU->PSR), PSR_P(CPU->PSR));
			if (PSR_N(CPU->PSR) | PSR_P(CPU->PSR)) {
				//printf("I'm here!!!%04X", CPU->PC);
				CPU->PC = CPU->PC + 1 + SEXT_IMM9(currentInstr);}
			else {CPU->PC = CPU->PC + 1;}
			break;
		case 0x6: // BRnz
			if (PSR_N(CPU->PSR) | PSR_Z(CPU->PSR)) {CPU->PC = CPU->PC + 1 + SEXT_IMM9(currentInstr);}
			else {CPU->PC = CPU->PC + 1;}
			break;
		case 0x7: // BRnzp
			CPU->PC = CPU->PC + 1 + SEXT_IMM9(currentInstr);
			break;		
	}
}

/*
 * Parses rest of arithmetic operation and prints out.
 */
void ArithmeticOp(MachineState* CPU, FILE* output)
{
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction
	signed short int result;
	signed short int Rd = INSN_11_9(currentInstr);
	signed short int Rs = INSN_8_6(currentInstr);
	signed short int Rt = INSN_2_0(currentInstr);

	if (INSN_5(currentInstr)) {
		// Rd = Rs + SEXT(IMM5)
		result = CPU->R[Rs] + SEXT_IMM5(currentInstr);
	} else {
		switch (INSN_5_3(currentInstr)) {
			case 0x0: // Rd = Rs + Rt
				result = CPU->R[Rs] + CPU->R[Rt];
				break;
			case 0x1: // Rd = Rs * Rt
				result = CPU->R[Rs] * CPU->R[Rt];
				break;
			case 0x2: // Rd = Rs - Rt
				result = CPU->R[Rs] - CPU->R[Rt];
				break;
			case 0x3: // Rd = Rs / Rt
				result = CPU->R[Rs] / CPU->R[Rt];
				break;
		}

	}
	CPU->R[Rd] = result;
	CPU->rdMux_CTL = Rd;
	CPU->regInputVal = result;
	CPU->regFile_WE = 1;
	CPU->NZP_WE = 1;
	CPU->DATA_WE = 0;

	SetNZP(CPU, result);
	WriteOut(CPU, output);
	CPU->PC = CPU->PC + 1;
}

/*
 * Parses rest of comparative operation and prints out.
 */
void ComparativeOp(MachineState* CPU, FILE* output)
{
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction
	short int Rs0;
	short int Rt0;
	unsigned short int Rs1;
	unsigned short int Rt1;
	short int Rs2;
	short int IMM71;
	unsigned short int Rs3;
	unsigned short int IMM72;
	short int result;

	switch (INSN_8_7(currentInstr)) {
		case 0x0: // NZP = signed-CC(Rs-Rt)
			Rs0 = INSN_11_9(currentInstr);
			Rt0 = INSN_2_0(currentInstr);
			result = CPU->R[Rs0] - CPU->R[Rt0];
			break;
		case 0x1: // NZP = unsigned-CC(Rs-Rt)
			Rs1 = INSN_11_9(currentInstr);
			Rt1 = INSN_2_0(currentInstr);
			result = CPU->R[Rs1] - CPU->R[Rt1];
			break;
		case 0x2: // NZP = signed-CC(Rs-SEXT(IMM7))
			Rs2 = INSN_11_9(currentInstr);
			IMM71 = SEXT_IMM7(currentInstr);
			result = CPU->R[Rs2] - IMM71;
			break;
		case 0x3: // NZP = unsigned-CC(Rs-UIMM7)
			Rs3 = INSN_11_9(currentInstr);
			IMM72 = INSN_IMM7(currentInstr);
			result = CPU->R[Rs3] - IMM72;
			break;
	}

	CPU->regFile_WE = 0;
	CPU->NZP_WE = 1;
	CPU->DATA_WE = 0;

	SetNZP(CPU, result);
	WriteOut(CPU, output);
	CPU->PC = CPU->PC + 1;
}

/*
 * Parses rest of logical operation and prints out.
 */
void LogicalOp(MachineState* CPU, FILE* output)
{
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction
	unsigned short int result;
	unsigned short int Rd = INSN_11_9(currentInstr);
	unsigned short int Rs = INSN_8_6(currentInstr);
	unsigned short int Rt = INSN_2_0(currentInstr);
	unsigned short int IMM5 = SEXT_IMM5(currentInstr);

	if (INSN_5(currentInstr)) {
		// Rd = Rs & SEXT(IMM5)
		result = CPU->R[Rs] & IMM5;
	} else {
		switch (INSN_5_3(currentInstr)) {
			case 0x0: // Rd = Rs & Rt
				result = CPU->R[Rs] + CPU->R[Rt];
				break;
			case 0x1: // Rd = ~Rs
				result = ~CPU->R[Rs];
				break;
			case 0x2: // Rd = Rs | Rt
				result = CPU->R[Rs] | CPU->R[Rt];
				break;
			case 0x3: // Rd = Rs ^ Rt
				result = CPU->R[Rs] ^ CPU->R[Rt];
				break;
		}
	}
	CPU->R[Rd] = result;
	CPU->rdMux_CTL = Rd;
	CPU->regInputVal = result;
	CPU->regFile_WE = 1;
	CPU->NZP_WE = 1;
	CPU->DATA_WE = 0;

	SetNZP(CPU, result);
	WriteOut(CPU, output);
	CPU->PC = CPU->PC + 1;
}

/*
 * Parses rest of jump operation and prints out.
 */
void JumpOp(MachineState* CPU, FILE* output)
{
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction

	CPU->regFile_WE = 0;
	CPU->NZP_WE = 0;
	CPU->DATA_WE = 0;
	WriteOut(CPU, output);
	if (INSN_11(currentInstr)) {
		// JMP
		CPU->PC = CPU->PC + 1 + SEXT_IMM11(currentInstr);
	} else {
		// JMPR
		CPU->PC = CPU->R[INSN_8_6(currentInstr)];
	}
}

/*
 * Parses rest of JSR operation and prints out.
 */
void JSROp(MachineState* CPU, FILE* output)
{
	unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction

	if (INSN_11(currentInstr)) {
		// JSR
		CPU->R[7] = CPU->PC + 1;
		CPU->rdMux_CTL = 7;
		CPU->regInputVal = CPU->PC + 1;
		CPU->regFile_WE = 1;
		CPU->NZP_WE = 1;
		CPU->DATA_WE = 0;
	} else {
		// JSRR
		CPU->PC = INSN_9_7(currentInstr);
		CPU->R[7] = CPU->PC + 1;
		CPU->rdMux_CTL = 7;
		CPU->regInputVal = CPU->PC + 1;
		CPU->regFile_WE = 1;
		CPU->NZP_WE = 1;
		CPU->DATA_WE = 0;
	}

	SetNZP(CPU, CPU->regInputVal);
	WriteOut(CPU, output);
	CPU->PC = (CPU->PC & 0x8000) | (INSN_IMM11(currentInstr) << 4);
}

/*
 * Parses rest of shift/mod operations and prints out.
 */
void ShiftModOp(MachineState* CPU, FILE* output)
{
  unsigned short int currentInstr = CPU->memory[CPU->PC]; // Retrieve current instruction
	unsigned short int Rd = INSN_11_9(currentInstr);
	unsigned short int Rs = INSN_8_6(currentInstr);
	unsigned short int Rt = INSN_2_0(currentInstr);
	unsigned short int UIMM4 = INSN_IMM4(currentInstr);
	unsigned short int uns_operand;
	short int s_operand;
	unsigned short int result;
	short int mod_operand1;
	short int mod_operand2;

	switch (INSN_5_4(currentInstr)) {
		case 0x0: // Rd = Rs << UIMM4
			uns_operand = CPU->R[Rs];
			result = uns_operand << UIMM4;
			break;
		case 0x1: // Rd = Rs >>> UIMM4
			s_operand = CPU->R[Rs];
			result = s_operand >> UIMM4;
			break;
		case 0x2: // Rd = Rs >> UIMM4;
			uns_operand = CPU->R[Rs];
			result = uns_operand >> UIMM4;
			break;
		case 0x3: // Rd = Rs % Rt
			mod_operand1 = CPU->R[Rs];
			mod_operand2 = CPU->R[Rt];
			result = mod_operand1 % mod_operand2;
			break;
	}

	CPU->R[Rd] = result;
	CPU->rdMux_CTL = Rd;
	CPU->regInputVal = result;
	CPU->regFile_WE = 1;
	CPU->NZP_WE = 1;
	CPU->DATA_WE = 0;

	SetNZP(CPU, result);
	WriteOut(CPU, output);
	CPU->PC = CPU->PC + 1;
}

/*
 * Set the NZP bits in the PSR.
 */
void SetNZP(MachineState* CPU, short result)
{
	// Clear NZP bits
	CPU->PSR = CPU->PSR & 0xFFF8;

	// Set NZP bits
	if (result > 0) {
		CPU->PSR = CPU->PSR | 0x1;
		CPU->NZPVal = 1;
	} else if (result == 0) {
		CPU->PSR = CPU->PSR | 0x2;
		CPU->NZPVal = 2;
	} else {
		CPU->PSR = CPU->PSR | 0x4;
		CPU->NZPVal = 4;
	}

	//printf("NZP: %d%d%d @ Instruction %04X\n", PSR_N(CPU->PSR), PSR_Z(CPU->PSR), PSR_P(CPU->PSR), CPU->PC);
}
