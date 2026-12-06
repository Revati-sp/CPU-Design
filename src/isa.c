/*
 * The instruction table. The decoder, the printout code and the tests
 * all read from this, so if an instruction changes it only changes here.
 */
#include "isa.h"

const InstrInfo ISA[NUM_INSTRUCTIONS] = {
    /* mnemonic format     encoding               operands      operation                       flags */
    {"NOP",   F_NONE,    "0000 00 00 00000000", "-",          "no operation",                 "-"  },
    {"LDI",   F_REG_IMM, "0001 aa 00 iiiiiiii", "Ra, imm8",   "Ra <- imm8",                   "-"  },
    {"LOAD",  F_REG_MEM, "0010 aa 00 dddddddd", "Ra, [addr]", "Ra <- RAM[addr]",              "-"  },
    {"STORE", F_REG_MEM, "0011 aa 00 dddddddd", "Ra, [addr]", "RAM[addr] <- Ra",              "-"  },
    {"MOV",   F_REG_REG, "0100 aa bb 00000000", "Ra, Rb",     "Ra <- Rb",                     "-"  },
    {"ADD",   F_REG_REG, "0101 aa bb 00000000", "Ra, Rb",     "Ra <- Ra + Rb",                "Z N"},
    {"SUB",   F_REG_REG, "0110 aa bb 00000000", "Ra, Rb",     "Ra <- Ra - Rb",                "Z N"},
    {"MUL",   F_REG_REG, "0111 aa bb 00000000", "Ra, Rb",     "Ra <- Ra * Rb (low 8 bits)",   "Z N"},
    {"INC",   F_REG,     "1000 aa 00 00000000", "Ra",         "Ra <- Ra + 1",                 "Z N"},
    {"DEC",   F_REG,     "1001 aa 00 00000000", "Ra",         "Ra <- Ra - 1",                 "Z N"},
    {"CMP",   F_REG_REG, "1010 aa bb 00000000", "Ra, Rb",     "Ra - Rb (flags only)",         "Z N"},
    {"JMP",   F_ADDR,    "1011 00 00 dddddddd", "addr",       "PC <- addr",                   "-"  },
    {"JZ",    F_ADDR,    "1100 00 00 dddddddd", "addr",       "if Z = 1: PC <- addr",         "-"  },
    {"JNZ",   F_ADDR,    "1101 00 00 dddddddd", "addr",       "if Z = 0: PC <- addr",         "-"  },
    {"PUSH",  F_REG,     "1110 aa 00 00000000", "Ra",         "SP <- SP-1; RAM[SP] <- Ra",    "-"  },
    {"POP",   F_REG,     "1110 aa 01 00000000", "Ra",         "Ra <- RAM[SP]; SP <- SP+1",    "-"  },
    {"CALL",  F_ADDR,    "1110 00 10 dddddddd", "addr",       "push PC; PC <- addr",          "-"  },
    {"RET",   F_NONE,    "1110 00 11 00000000", "-",          "PC <- RAM[SP]; SP <- SP+1",    "-"  },
    {"HALT",  F_NONE,    "1111 00 00 00000000", "-",          "stop the clock",               "-"  },
};

/* Opcodes 0x0-0xD map straight to rows 0-13. The stack ops come next
   (rows 14-17, picked by rb) and HALT is the last row. */
const InstrInfo *isa_info(u16 word)
{
    int op = OPCODE(word);
    if (op == OP_STACK)
        return &ISA[14 + RB(word)];
    if (op == OP_HALT)
        return &ISA[18];
    return &ISA[op];
}

/* Legal = every field the instruction doesn't use is zero.
   For the stack group rb is really part of the opcode, so it counts as used. */
int isa_valid(u16 word)
{
    Format f = isa_info(word)->format;
    int uses_ra  = (f == F_REG_IMM || f == F_REG_MEM || f == F_REG_REG || f == F_REG);
    int uses_rb  = (f == F_REG_REG || OPCODE(word) == OP_STACK);
    int uses_imm = (f == F_REG_IMM || f == F_REG_MEM || f == F_ADDR);

    if (!uses_ra  && RA(word))    return 0;
    if (!uses_rb  && RB(word))    return 0;
    if (!uses_imm && IMM(word))   return 0;
    return 1;
}
