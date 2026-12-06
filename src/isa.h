/*
 * MiniCPU-8 instruction set.
 *
 * Each instruction is a single 16-bit word. In RAM it takes two bytes,
 * high byte first: RAM[PC] holds bits 15..8 and RAM[PC+1] holds bits 7..0.
 *
 *     15      12 11  10 9    8 7                0
 *    +---------+------+------+------------------+
 *    | opcode  |  ra  |  rb  |   imm8 / addr8   |
 *    +---------+------+------+------------------+
 *      4 bits   2 bits 2 bits       8 bits
 *
 * We ran out of opcodes, so 1110 is shared by the four stack instructions.
 * For those the rb field isn't a register, it says which one it is:
 * 00 = PUSH, 01 = POP, 10 = CALL, 11 = RET.
 *
 * Any field an instruction doesn't use has to be 0 or the CPU faults.
 * This keeps the decoding unambiguous (one word, one meaning).
 */
#ifndef ISA_H
#define ISA_H

typedef unsigned char  u8;   /* registers, RAM cells, addresses */
typedef unsigned short u16;  /* a full instruction word */

/* opcodes, bits 15..12 */
enum {
    OP_NOP   = 0x0,  /* 0000  do nothing                          */
    OP_LDI   = 0x1,  /* 0001  Ra <- imm8                          */
    OP_LOAD  = 0x2,  /* 0010  Ra <- RAM[addr8]                    */
    OP_STORE = 0x3,  /* 0011  RAM[addr8] <- Ra                    */
    OP_MOV   = 0x4,  /* 0100  Ra <- Rb                            */
    OP_ADD   = 0x5,  /* 0101  Ra <- Ra + Rb          (sets Z, N)  */
    OP_SUB   = 0x6,  /* 0110  Ra <- Ra - Rb          (sets Z, N)  */
    OP_MUL   = 0x7,  /* 0111  Ra <- Ra * Rb, low 8 bits (Z, N)    */
    OP_INC   = 0x8,  /* 1000  Ra <- Ra + 1           (sets Z, N)  */
    OP_DEC   = 0x9,  /* 1001  Ra <- Ra - 1           (sets Z, N)  */
    OP_CMP   = 0xA,  /* 1010  Ra - Rb, only the flags change      */
    OP_JMP   = 0xB,  /* 1011  PC <- addr8                         */
    OP_JZ    = 0xC,  /* 1100  jump if Z = 1                       */
    OP_JNZ   = 0xD,  /* 1101  jump if Z = 0                       */
    OP_STACK = 0xE,  /* 1110  PUSH/POP/CALL/RET, see below        */
    OP_HALT  = 0xF   /* 1111  stop                                */
};

/* stack group (opcode 1110), the operation goes in rb */
enum {
    STK_PUSH = 0x0,  /* 1110 aa 00 00000000  SP <- SP-1; RAM[SP] <- Ra    */
    STK_POP  = 0x1,  /* 1110 aa 01 00000000  Ra <- RAM[SP]; SP <- SP+1    */
    STK_CALL = 0x2,  /* 1110 00 10 dddddddd  push return addr, PC <- addr8 */
    STK_RET  = 0x3   /* 1110 00 11 00000000  PC <- RAM[SP]; SP <- SP+1    */
};

/* register numbers as they appear in ra/rb */
enum { R0 = 0, R1 = 1, R2 = 2, R3 = 3 };
#define NUM_REGS 4

/* pack fields into a word / pull them back out */
#define WORD(op, ra, rb, imm) \
    ((u16)(((op) << 12) | ((ra) << 10) | ((rb) << 8) | (imm)))

#define OPCODE(w) (((w) >> 12) & 0xF)
#define RA(w)     (((w) >> 10) & 0x3)
#define RB(w)     (((w) >>  8) & 0x3)
#define IMM(w)    ((w) & 0xFF)

/* which fields each instruction actually uses */
typedef enum {
    F_NONE,     /* NOP, HALT, RET */
    F_REG_IMM,  /* LDI Ra, imm8 */
    F_REG_MEM,  /* LOAD/STORE Ra, [addr8] */
    F_REG_REG,  /* MOV ADD SUB MUL CMP */
    F_REG,      /* INC DEC PUSH POP */
    F_ADDR      /* JMP JZ JNZ CALL */
} Format;

/* one row of the instruction table in isa.c */
typedef struct {
    const char *mnemonic;   /* "ADD" */
    Format      format;
    const char *encoding;   /* bit pattern, e.g. "0101 aa bb 00000000" */
    const char *operands;   /* "Ra, Rb" */
    const char *operation;  /* RTL description for the printout */
    const char *flags;      /* "Z N" if it sets flags, "-" if not */
} InstrInfo;

#define NUM_INSTRUCTIONS 19
extern const InstrInfo ISA[NUM_INSTRUCTIONS];

const InstrInfo *isa_info(u16 word);   /* look up the table row for a word */
int isa_valid(u16 word);               /* 0 if an unused field is non-zero */

#endif
