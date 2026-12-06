/*
 * The three demo programs.
 *
 * Programs 1 and 3 started out as C (programs/add.c, programs/factorial.c).
 * We translated them by hand, C to assembly, then each assembly line to a
 * 16-bit word. Program 2 was written straight in assembly
 * (programs/multiply.asm) and then encoded by hand the same way.
 *
 * Where things end up in memory:
 *     code    starts at 0x00 (0x00-0x09 for programs 1 and 2,
 *             0x00-0x1D for program 3)
 *     data    programs 1-2: a = 0xF0, b = 0xF1, c = 0xF2
 *             program 3:    result = 0xF0
 *     stack   only program 3 uses it (return addresses and saved n)
 *
 * The words are written with WORD(opcode, ra, rb, imm8) using binary
 * literals so they match the oooo aa bb iiiiiiii layout. 0b... isn't
 * standard C99 but gcc and clang both accept it.
 */
#include "programs.h"

/* ---- Program 1 (C): c = a + b with a = 40, b = 25, so c = 65 ('A') ---- */
static const char *add_c_source[] = {
    "unsigned char a = 40;   /* RAM[0xF0] */",
    "unsigned char b = 25;   /* RAM[0xF1] */",
    "unsigned char c;        /* RAM[0xF2] */",
    "",
    "c = a + b;              /* c = 65    */",
    0
};

static const u16 add_code[] = {
    /*        opcode  ra    rb    imm8 / addr8         addr  assembly           */
    WORD(0b0010, 0b00, 0b00, 0b11110000),  /* 0x00  LOAD  R0, [0xF0]          */
    WORD(0b0010, 0b01, 0b00, 0b11110001),  /* 0x02  LOAD  R1, [0xF1]          */
    WORD(0b0101, 0b00, 0b01, 0b00000000),  /* 0x04  ADD   R0, R1              */
    WORD(0b0011, 0b00, 0b00, 0b11110010),  /* 0x06  STORE R0, [0xF2]          */
    WORD(0b1111, 0b00, 0b00, 0b00000000),  /* 0x08  HALT                      */
};

static const char *add_c_meaning[] = {
    "R0 = a",
    "R1 = b",
    "R0 = a + b",
    "c = R0",
    "end of program",
};

static const DataByte add_data[] = {
    {0xF0, 40, "a"},
    {0xF1, 25, "b"},
    {0xF2,  0, "c"},
};

const Program PROGRAM_ADD = {
    "add", "ADD two numbers  (c = a + b)", "C", "programs/add.c",
    add_c_source, add_code, add_c_meaning, 5,
    add_data, 3,
    0xF2, 65, 5,
    0xF0, 4, 0
};

/* ---- Program 2 (assembly): c = a * b with a = 8, b = 9, so c = 72 ('H') ---- */
static const char *mul_asm_source[] = {
    "; data:  0xF0 a = 8    0xF1 b = 9    0xF2 c = 0",
    "",
    "LOAD  R0, [0xF0]        ; R0 <- a",
    "LOAD  R1, [0xF1]        ; R1 <- b",
    "MUL   R0, R1            ; R0 <- R0 * R1",
    "STORE R0, [0xF2]        ; c  <- R0",
    "HALT                    ; stop the clock",
    0
};

static const u16 mul_code[] = {
    /*        opcode  ra    rb    imm8 / addr8         addr  assembly           */
    WORD(0b0010, 0b00, 0b00, 0b11110000),  /* 0x00  LOAD  R0, [0xF0]          */
    WORD(0b0010, 0b01, 0b00, 0b11110001),  /* 0x02  LOAD  R1, [0xF1]          */
    WORD(0b0111, 0b00, 0b01, 0b00000000),  /* 0x04  MUL   R0, R1              */
    WORD(0b0011, 0b00, 0b00, 0b11110010),  /* 0x06  STORE R0, [0xF2]          */
    WORD(0b1111, 0b00, 0b00, 0b00000000),  /* 0x08  HALT                      */
};

static const char *mul_meaning[] = {
    "R0 <- a",
    "R1 <- b",
    "R0 <- R0 * R1",
    "c  <- R0",
    "stop the clock",
};

static const DataByte mul_data[] = {
    {0xF0, 8, "a"},
    {0xF1, 9, "b"},
    {0xF2, 0, "c"},
};

const Program PROGRAM_MUL = {
    "mul", "MULTIPLY two numbers  (c = a * b)", "ASSEMBLY", "programs/multiply.asm",
    mul_asm_source, mul_code, mul_meaning, 5,
    mul_data, 3,
    0xF2, 72, 5,
    0xF0, 4, 0
};

/* ---- Program 3 (C, recursive): factorial(5) = 120 ('x') ---- */
static const char *fact_c_source[] = {
    "unsigned char result;                     /* RAM[0xF0] */",
    "",
    "unsigned char factorial(unsigned char n)  /* n in R0   */",
    "{",
    "    if (n == 0)",
    "        return 1;",
    "    return n * factorial(n - 1);",
    "}",
    "",
    "result = factorial(5);                    /* in main() */",
    0
};

static const u16 fact_code[] = {
    /*        opcode  ra    rb    imm8 / addr8         addr  assembly           */
    WORD(0b0001, 0b00, 0b00, 0b00000101),  /* 0x00  LDI   R0, 5   main:      */
    WORD(0b1110, 0b00, 0b10, 0b00001000),  /* 0x02  CALL  0x08 (factorial)   */
    WORD(0b0011, 0b00, 0b00, 0b11110000),  /* 0x04  STORE R0, [0xF0]         */
    WORD(0b1111, 0b00, 0b00, 0b00000000),  /* 0x06  HALT                     */
    WORD(0b0001, 0b01, 0b00, 0b00000000),  /* 0x08  LDI   R1, 0   factorial: */
    WORD(0b1010, 0b00, 0b01, 0b00000000),  /* 0x0A  CMP   R0, R1             */
    WORD(0b1100, 0b00, 0b00, 0b00011010),  /* 0x0C  JZ    0x1A (base_case)   */
    WORD(0b1110, 0b00, 0b00, 0b00000000),  /* 0x0E  PUSH  R0                 */
    WORD(0b1001, 0b00, 0b00, 0b00000000),  /* 0x10  DEC   R0                 */
    WORD(0b1110, 0b00, 0b10, 0b00001000),  /* 0x12  CALL  0x08 (factorial)   */
    WORD(0b1110, 0b01, 0b01, 0b00000000),  /* 0x14  POP   R1                 */
    WORD(0b0111, 0b00, 0b01, 0b00000000),  /* 0x16  MUL   R0, R1             */
    WORD(0b1110, 0b00, 0b11, 0b00000000),  /* 0x18  RET                      */
    WORD(0b0001, 0b00, 0b00, 0b00000001),  /* 0x1A  LDI   R0, 1   base_case: */
    WORD(0b1110, 0b00, 0b11, 0b00000000),  /* 0x1C  RET                      */
};

static const char *fact_meaning[] = {
    "main: n = 5",
    "R0 = factorial(5)",
    "result = R0",
    "return 0;",
    "factorial: R1 = 0",
    "if (n == 0)",
    "  goto base_case",
    "save n on the stack",
    "n - 1",
    "R0 = factorial(n - 1)",
    "R1 = saved n",
    "R0 = factorial(n-1) * n",
    "return R0",
    "base_case: return 1",
    "return R0",
};

static const DataByte fact_data[] = {
    {0xF0, 0, "result"},
};

const Program PROGRAM_FACT = {
    "fact", "RECURSIVE FACTORIAL  (result = factorial(5))", "C", "programs/factorial.c",
    fact_c_source, fact_code, fact_meaning, 15,
    fact_data, 1,
    0xF0, 120, 54,
    0xE4, 14, "factorial"
};

/* ---- loader ---- */

/* Copies the words into RAM (high byte first) and then the data bytes. */
void program_load(const Program *p, Bus *bus)
{
    int i;
    u8 addr = CODE_START;

    ram_clear(bus->ram);
    for (i = 0; i < p->code_len; i++) {
        bus_write(bus, addr++, (u8)(p->code[i] >> 8));    /* bits 15..8 */
        bus_write(bus, addr++, (u8)(p->code[i] & 0xFF));  /* bits  7..0 */
    }
    for (i = 0; i < p->data_len; i++)
        bus_write(bus, p->data[i].addr, p->data[i].value);
    bus_idle(bus);
}
