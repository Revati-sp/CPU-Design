/*
 * The simulated hardware: RAM, bus, ALU and CPU.
 *
 *     +--------------------------- CPU ---------------------------+
 *     |  CONTROL UNIT      special: PC  SP  IR  MAR  MDR          |
 *     |  (clock, phase)    general: R0  R1  R2  R3                |
 *     |  ALU (A, B, Y)     flags  : Z  N                          |
 *     +-------------------------------+---------------------------+
 *                                     |  address (8) / data (8) / control
 *     ================================+=========================== BUS
 *                                     |
 *                          +----------+----------+
 *                          |  RAM  256 x 8 bits  |
 *                          +---------------------+
 *
 * The CPU doesn't read RAM directly. Everything goes over the bus: MAR
 * drives the address lines, MDR sits on the data lines, and the control
 * line says READ or WRITE.
 */
#ifndef MACHINE_H
#define MACHINE_H

#include "isa.h"

/* --- RAM: 256 bytes, so an address fits in one byte --- */
#define RAM_SIZE 256

/* Memory map:
 *     0x00 - 0x7F   CODE   128 B   program, PC starts at 0x00
 *     0x80 - 0xBF   HEAP    64 B   reserved, none of our programs use it
 *     0xC0 - 0xEF   STACK   48 B   grows down from 0xF0 toward the heap
 *     0xF0 - 0xFF   DATA    16 B   globals
 */
#define CODE_START   0x00
#define HEAP_START   0x80
#define STACK_START  0xC0     /* bottom of the stack area */
#define DATA_START   0xF0
#define SP_EMPTY     0xF0     /* SP value when nothing is pushed */

typedef struct {
    u8 cell[RAM_SIZE];
} RAM;

void ram_clear(RAM *ram);

/* --- bus --- */
typedef enum { BUS_IDLE, BUS_READ, BUS_WRITE } BusControl;

typedef struct {
    u8         address;   /* driven by MAR */
    u8         data;      /* to/from MDR */
    BusControl control;
    RAM       *ram;       /* only one device on our bus */
} Bus;

void bus_init (Bus *bus, RAM *ram);
void bus_idle (Bus *bus);
u8   bus_read (Bus *bus, u8 address);
void bus_write(Bus *bus, u8 address, u8 data);

/* --- ALU: two inputs A and B, result Y, plus the Z and N outputs --- */
typedef enum { ALU_NONE, ALU_ADD, ALU_SUB, ALU_MUL, ALU_INC, ALU_DEC, ALU_CMP } AluOp;

typedef struct {
    AluOp op;      /* ALU_NONE if this instruction didn't use it */
    u8    a, b;
    u8    y;       /* wraps around at 256 */
    u8    z, n;    /* z: y == 0,  n: top bit of y */
} ALU;

u8 alu_compute(ALU *alu, AluOp op, u8 a, u8 b);

/* --- CPU --- */

/* every instruction takes 4 clock cycles: */
typedef enum {
    PHASE_FETCH_HI,   /* cycle 1: IR[15:8] <- RAM[PC], PC <- PC + 1  */
    PHASE_FETCH_LO,   /* cycle 2: IR[7:0]  <- RAM[PC], PC <- PC + 1  */
    PHASE_DECODE,     /* cycle 3: split IR into its fields           */
    PHASE_EXECUTE     /* cycle 4: actually do it                     */
} Phase;
#define CYCLES_PER_INSTRUCTION 4

typedef enum {
    FAULT_NONE,
    FAULT_RESERVED_BITS,   /* unused field wasn't zero */
    FAULT_BAD_PC,          /* odd PC, instructions are 2 bytes */
    FAULT_STACK_OVERFLOW,  /* push when SP is already at 0xC0 */
    FAULT_STACK_UNDERFLOW  /* pop when the stack is empty */
} Fault;

typedef struct {
    u8  pc;            /* next byte to fetch */
    u8  sp;            /* points at the top byte on the stack */
    u16 ir;            /* instruction being executed */
    u8  mar;
    u8  mdr;

    u8  r[NUM_REGS];   /* R0-R3 */

    u8  z;             /* flags */
    u8  n;

    ALU alu;

    /* control unit state */
    Phase         phase;                 /* what the next tick will do */
    u8            opcode, ra, rb, imm;   /* filled in during decode */
    unsigned long clock;                 /* cycle counter */
    int           halted;                /* set by HALT or by a fault */
    Fault         fault;

    Bus *bus;
} CPU;

void  cpu_reset(CPU *cpu, Bus *bus);
Phase cpu_clock_tick(CPU *cpu);   /* one cycle; returns the phase it ran */

#endif
