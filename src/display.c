/*
 * All the output formatting lives here. printf is the only library
 * function the project uses, and this is the only file that calls it.
 *
 * How values are shown:
 *   bytes as 8 binary digits, instruction words split as oooo aa bb iiiiiiii
 *   hex as 0x..
 *   ASCII as 'c' if printable, otherwise ' .'
 *   a * next to something means the last instruction changed it
 */
#include <stdio.h>
#include "display.h"

#define LINE  "=========================================================================================="
#define THIN  "------------------------------------------------------------------------------------------"

/* ---- helpers ---- */

static void spaces(int n)
{
    while (n-- > 0)
        printf(" ");
}

/* print the low `bits` bits of value, MSB first */
static void print_bits(unsigned value, int bits)
{
    while (bits-- > 0)
        printf("%c", ((value >> bits) & 1) ? '1' : '0');
}

/* word with spaces between the fields */
static void print_fields(u16 w)
{
    print_bits(OPCODE(w), 4); printf(" ");
    print_bits(RA(w), 2);     printf(" ");
    print_bits(RB(w), 2);     printf(" ");
    print_bits(IMM(w), 8);
}

/* 'A' style if printable, " ." otherwise */
static void print_ascii(u8 c)
{
    if (c >= 0x20 && c <= 0x7E)
        printf("'%c'", c);
    else
        printf(" .");
}

static char changed(int c)
{
    return c ? '*' : ' ';
}

/* Prints the assembly for a word, like "LOAD  R0, [0xF0]".
   Returns the length so callers can pad the next column. */
static int disassemble(u16 w)
{
    const InstrInfo *in = isa_info(w);

    if (!isa_valid(w))
        return printf("(invalid 0x%04X)", w);
    switch (in->format) {
    case F_NONE:    return printf("%s", in->mnemonic);
    case F_REG_IMM: return printf("%-5s R%d, %d", in->mnemonic, RA(w), IMM(w));
    case F_REG_MEM: return printf("%-5s R%d, [0x%02X]", in->mnemonic, RA(w), IMM(w));
    case F_REG_REG: return printf("%-5s R%d, R%d", in->mnemonic, RA(w), RB(w));
    case F_REG:     return printf("%-5s R%d", in->mnemonic, RA(w));
    case F_ADDR:    return printf("%-5s 0x%02X", in->mnemonic, IMM(w));
    default:        return printf("(invalid 0x%04X)", w);
    }
}

/* ---- architecture diagram and ISA table ---- */

void show_architecture(void)
{
    printf("%s\n", LINE);
    printf(" MiniCPU-8 : 8-bit CPU, 16-bit instructions, 256-byte RAM\n");
    printf("%s\n", LINE);
    printf("   +------------------------------- CPU --------------------------------+\n");
    printf("   |  CONTROL UNIT : clock, phase FETCH -> DECODE -> EXECUTE             |\n");
    printf("   |  SPECIAL REGS : PC (8)   SP (8)   IR (16)   MAR (8)   MDR (8)       |\n");
    printf("   |  GENERAL REGS : R0  R1  R2  R3   (8 bits each)                      |\n");
    printf("   |  ALU          : ADD SUB MUL INC DEC CMP  (A, B -> Y)    FLAGS: Z  N |\n");
    printf("   +-------------------------------------+------------------------------+\n");
    printf("            MAR -> address bus (8 bits)  |  MDR <-> data bus (8 bits)\n");
    printf("            READ / WRITE control line    |\n");
    printf("   ======================================+=================== SYSTEM BUS\n");
    printf("                                         |\n");
    printf("                          +--------------+--------------+\n");
    printf("                          |        RAM  256 x 8 bits    |\n");
    printf("                          |  0x00-0x7F CODE  (program)  |\n");
    printf("                          |  0x80-0xBF HEAP  (unused)   |\n");
    printf("                          |  0xC0-0xEF STACK (grows v)  |\n");
    printf("                          |  0xF0-0xFF DATA  (globals)  |\n");
    printf("                          +-----------------------------+\n\n");
}

/* opcode for row i of the table (reverse of isa_info) */
static int row_opcode(int i)
{
    if (i >= 14 && i <= 17)
        return OP_STACK;
    return (i == 18) ? OP_HALT : i;
}

void show_isa_table(void)
{
    int i;

    printf("%s\n", LINE);
    printf(" INSTRUCTION SET   (word = oooo aa bb iiiiiiii : opcode, reg A, reg B, imm8/addr8)\n");
    printf("%s\n", LINE);
    printf("  MNEMONIC  OPCODE  BINARY ENCODING      OPERANDS    OPERATION                   FLAGS\n");
    printf("  --------  ------  -------------------  ----------  --------------------------  -----\n");
    for (i = 0; i < NUM_INSTRUCTIONS; i++) {
        const InstrInfo *in = &ISA[i];
        printf("  %-8s  0x%X     %s  %-10s  %-26s  %s\n", in->mnemonic, row_opcode(i),
               in->encoding, in->operands, in->operation, in->flags);
    }
    printf("  Registers: 00 = R0, 01 = R1, 10 = R2, 11 = R3.   Unused fields must be 0.\n");
    printf("  Opcode 1110: bits 9..8 pick the stack operation (00 PUSH, 01 POP, 10 CALL, 11 RET).\n");
    printf("  Flags: Z = 1 if result is 0;  N = bit 7 of result.  Arithmetic wraps modulo 256.\n");
    printf("  Stack: 0xC0-0xEF, grows down; SP = 0xF0 when empty.\n\n");
}

/* ---- program listing: source and our hand translation ---- */

void show_program(const Program *p)
{
    int i, is_c;

    printf("%s\n", LINE);
    printf(" PROGRAM : %s\n", p->title);
    printf("%s\n", LINE);

    is_c = (p->lang[0] == 'C');

    printf("[1] %s SOURCE  (%s)\n\n", p->lang, p->src_file);
    for (i = 0; p->source[i]; i++) {
        if (p->source[i][0])
            printf("      %s", p->source[i]);
        printf("\n");
    }

    if (is_c)
        printf("\n[2] HAND TRANSLATION  C -> ASSEMBLY -> BINARY  (words loaded into RAM, high byte first)\n\n");
    else
        printf("\n[2] HAND TRANSLATION  ASSEMBLY -> BINARY  (words loaded into RAM, high byte first)\n\n");
    printf("  ADDR  BINARY (oooo aa bb iiiiiiii)  HEX     ASSEMBLY           %s\n",
           is_c ? "C MEANING" : "MEANING");
    printf("  ----  ----------------------------  ------  -----------------  --------------\n");
    for (i = 0; i < p->code_len; i++) {
        u16 w = p->code[i];
        printf("  0x%02X  ", i * 2);
        print_fields(w);
        printf("           0x%04X  ", w);
        spaces(19 - disassemble(w));
        printf("%s\n", p->meaning[i]);
    }
    printf("\n  ADDR  BINARY    HEX   DEC  %s\n", is_c ? "C VARIABLE" : "VARIABLE");
    printf("  ----  --------  ----  ---  ----------\n");
    for (i = 0; i < p->data_len; i++) {
        printf("  0x%02X  ", p->data[i].addr);
        print_bits(p->data[i].value, 8);
        printf("  0x%02X  %3u  %s\n", p->data[i].value, p->data[i].value, p->data[i].name);
    }
    printf("\n");
}

/* ---- RAM dump: code on the left, data/stack on the right ---- */

/* variable name at addr, "" if there isn't one */
static const char *var_name(const Program *p, int addr)
{
    int i;
    for (i = 0; i < p->data_len; i++)
        if (p->data[i].addr == addr)
            return p->data[i].name;
    return "";
}

/* One cell, e.g. "0xF2  01000001  41*  'A'". Returns the width printed,
   which is one less when the ASCII part is " ." instead of 'c'. */
#define CELL_W 24
#define CELL_GAP 14
static int print_cell(const RAM *ram, int changed_addr, int addr)
{
    u8 v = ram->cell[addr];
    printf("0x%02X  ", addr);
    print_bits(v, 8);
    printf("  %02X%c  ", v, changed(addr == changed_addr));
    print_ascii(v);
    return (v >= 0x20 && v <= 0x7E) ? CELL_W : CELL_W - 1;
}

/* changed_addr is the byte the last instruction wrote (-1 if none).
   sp gets an arrow if the stack is in view. */
void show_ram(const char *title, const RAM *ram, int changed_addr, int sp, const Program *p)
{
    int code_rows = p->code_len * 2 + 2;      /* show a couple of zeros after the code */
    int view_start = p->view_start, view_rows = p->view_rows;
    int with_stack = (view_start < DATA_START);
    int row;

    printf("  %s\n", title);
    printf("  CODE AREA");
    spaces(CELL_W + CELL_GAP - 9);
    printf(with_stack ? "STACK + DATA AREA  (SP = 0x%02X)\n" : "DATA AREA\n", sp);
    printf("  ADDR  BINARY    HEX  ASCII");
    spaces(CELL_W + CELL_GAP - 26);
    printf("ADDR  BINARY    HEX  ASCII  VARIABLE\n");
    for (row = 0; row < code_rows || row < view_rows; row++) {
        int width = 0;
        printf("  ");
        if (row < code_rows)
            width = print_cell(ram, changed_addr, row);
        if (row < view_rows) {
            int addr = view_start + row;
            const char *label = var_name(p, addr);
            if (with_stack && addr == sp && sp != SP_EMPTY)
                label = "<- SP";
            spaces(CELL_W + CELL_GAP - width);
            width = print_cell(ram, changed_addr, addr);
            if (label[0]) {
                spaces(CELL_W + 2 - width);
                printf("%s", label);
            }
        }
        printf("\n");
    }
    printf("\n");
}

/* ---- per-instruction trace ---- */

/* copy everything we want to display out of the CPU and bus */
void take_snapshot(Snapshot *s, const CPU *cpu, Phase phase)
{
    int i;
    s->phase       = phase;
    s->bus_control = cpu->bus->control;
    s->bus_address = cpu->bus->address;
    s->bus_data    = cpu->bus->data;
    s->pc  = cpu->pc;   s->sp  = cpu->sp;   s->ir  = cpu->ir;
    s->mar = cpu->mar;  s->mdr = cpu->mdr;
    for (i = 0; i < NUM_REGS; i++)
        s->r[i] = cpu->r[i];
    s->z = cpu->z;      s->n = cpu->n;
    s->alu_op = cpu->alu.op;
    s->alu_a  = cpu->alu.a;  s->alu_b = cpu->alu.b;  s->alu_y = cpu->alu.y;
    s->opcode = cpu->opcode; s->ra = cpu->ra; s->rb = cpu->rb; s->imm = cpu->imm;
    s->clock  = cpu->clock;
    s->halted = cpu->halted;
    s->fault  = cpu->fault;
}

void show_execution_header(void)
{
    printf("[4] EXECUTION  (fetch-decode-execute, %d clock cycles per instruction)\n",
           CYCLES_PER_INSTRUCTION);
    printf("    '*' = changed by this instruction\n\n");
}

static const char *phase_name(Phase ph)
{
    switch (ph) {
    case PHASE_FETCH_HI:
    case PHASE_FETCH_LO: return "FETCH";
    case PHASE_DECODE:   return "DECODE";
    default:             return "EXECUTE";
    }
}

static const char *alu_symbol(AluOp op)
{
    switch (op) {
    case ALU_ADD: case ALU_INC:  return "+";
    case ALU_SUB: case ALU_DEC:
    case ALU_CMP:                return "-";
    case ALU_MUL:                return "*";
    default:                     return "?";
    }
}

/* micro-ops for the execute cycle of the stack instructions */
static void print_stack_ops(const Snapshot *cpu)
{
    switch (cpu->rb) {
    case STK_PUSH: printf("SP--, MAR<-SP, MDR<-R%d, RAM[MAR]<-MDR", cpu->ra); break;
    case STK_POP:  printf("MAR<-SP, MDR<-RAM[MAR], R%d<-MDR, SP++", cpu->ra); break;
    case STK_CALL: printf("SP--, MAR<-SP, MDR<-PC, RAM[MAR]<-MDR, PC<-0x%02X", cpu->imm); break;
    case STK_RET:  printf("MAR<-SP, MDR<-RAM[MAR], PC<-MDR, SP++"); break;
    }
}

/* RTL-style description of what happened in one cycle */
static void print_micro_ops(const Snapshot *cpu)
{
    int ra = cpu->ra, rb = cpu->rb;

    if (cpu->fault != FAULT_NONE && cpu->halted) {
        switch (cpu->fault) {
        case FAULT_RESERVED_BITS:   printf("FAULT: unused field not 0 -> CPU stopped"); return;
        case FAULT_BAD_PC:          printf("FAULT: PC is odd -> CPU stopped"); return;
        case FAULT_STACK_OVERFLOW:  printf("FAULT: stack full (SP = 0xC0) -> CPU stopped"); return;
        case FAULT_STACK_UNDERFLOW: printf("FAULT: stack empty (SP = 0xF0) -> CPU stopped"); return;
        default:                  break;
        }
    }

    switch (cpu->phase) {
    case PHASE_FETCH_HI:
        printf("MAR<-PC, MDR<-RAM[MAR], IR[15:8]<-MDR, PC<-PC+1");
        return;
    case PHASE_FETCH_LO:
        printf("MAR<-PC, MDR<-RAM[MAR], IR[7:0]<-MDR,  PC<-PC+1");
        return;
    case PHASE_DECODE:
        printf("opcode=");  print_bits(cpu->opcode, 4);
        printf(" (%s)  ra=", isa_info(cpu->ir)->mnemonic);  print_bits(ra, 2);
        printf("  rb=");    print_bits(rb, 2);
        printf("  imm8=");  print_bits(cpu->imm, 8);
        return;
    case PHASE_EXECUTE:
        break;
    }

    switch (cpu->opcode) {
    case OP_NOP:   printf("no operation"); break;
    case OP_LDI:   printf("R%d <- imm8 (%d)", ra, cpu->imm); break;
    case OP_LOAD:  printf("MAR<-0x%02X, MDR<-RAM[MAR], R%d<-MDR", cpu->imm, ra); break;
    case OP_STORE: printf("MAR<-0x%02X, MDR<-R%d, RAM[MAR]<-MDR", cpu->imm, ra); break;
    case OP_MOV:   printf("R%d <- R%d", ra, rb); break;
    case OP_ADD: case OP_SUB: case OP_MUL:
        printf("ALU: R%d <- R%d %s R%d; update Z N", ra, ra, alu_symbol(cpu->alu_op), rb); break;
    case OP_INC: case OP_DEC:
        printf("ALU: R%d <- R%d %s 1; update Z N", ra, ra, alu_symbol(cpu->alu_op)); break;
    case OP_CMP:   printf("ALU: R%d - R%d; update Z N only", ra, rb); break;
    case OP_JMP:   printf("PC <- 0x%02X", cpu->imm); break;
    case OP_JZ:    printf(cpu->z ? "Z=1 -> PC <- 0x%02X" : "Z=0 -> no jump (target 0x%02X)", cpu->imm); break;
    case OP_JNZ:   printf(!cpu->z ? "Z=0 -> PC <- 0x%02X" : "Z=1 -> no jump (target 0x%02X)", cpu->imm); break;
    case OP_STACK: print_stack_ops(cpu); break;
    case OP_HALT:  printf("stop the clock (PC stays on HALT)"); break;
    default:       break;
    }
}

static void print_bus(const Snapshot *s)
{
    if (s->bus_control == BUS_IDLE)
        printf("IDLE   ----  ----");
    else
        printf("%-5s  0x%02X  0x%02X", s->bus_control == BUS_READ ? "READ" : "WRITE",
               s->bus_address, s->bus_data);
}

/* left column of the register dump */
static void print_special(const char *name, unsigned v, unsigned old, int bits)
{
    printf("    %-3s = ", name);
    print_bits(v, bits);
    spaces(17 - bits);
    printf(bits == 16 ? "0x%04X%c   " : "0x%02X%c     ", v, changed(v != old));
}

/* right column: R0-R3 in binary, hex and decimal */
static void print_general(int i, u8 v, u8 old)
{
    printf("     R%d = ", i);
    print_bits(v, 8);
    printf("  0x%02X  %3u%s\n", v, v, v != old ? "*" : "");
}

/* cycles[] holds the state after each tick, before is the state going in */
void show_instruction(int number, const Snapshot *cycles, int count,
                      const Snapshot *before)
{
    int i;
    const Snapshot *after = &cycles[count - 1];

    /* header */
    printf("%s\n", THIN);
    printf(" INSTRUCTION %d | PC = 0x%02X | IR = ", number, before->pc);
    if (count >= 2) {
        print_fields(after->ir);
        printf(" = 0x%04X | ", after->ir);
        disassemble(after->ir);
    } else {
        printf("(not fetched)");
    }
    printf("\n%s\n", THIN);

    /* one line per clock cycle */
    printf("  CLK  PHASE    BUS: CTRL   ADDR  DATA   MICRO-OPERATIONS\n");
    for (i = 0; i < count; i++) {
        printf("  %03lu  %-7s       ", cycles[i].clock, phase_name(cycles[i].phase));
        print_bus(&cycles[i]);
        printf("   ");
        print_micro_ops(&cycles[i]);
        printf("\n");
    }

    /* registers, ALU, flags */
    printf("\n  CPU STATE after this instruction\n");
    printf("  SPECIAL-PURPOSE REGISTERS               GENERAL-PURPOSE REGISTERS (bin, hex, dec)\n");
    print_special("PC",  after->pc,  before->pc,  8);  print_general(0, after->r[0], before->r[0]);
    print_special("IR",  after->ir,  before->ir, 16);  print_general(1, after->r[1], before->r[1]);
    print_special("MAR", after->mar, before->mar, 8);  print_general(2, after->r[2], before->r[2]);
    print_special("MDR", after->mdr, before->mdr, 8);  print_general(3, after->r[3], before->r[3]);
    printf("    SP  = ");                  /* 5 special regs vs 4 general, so SP gets its own line */
    print_bits(after->sp, 8);
    printf("         0x%02X%s\n", after->sp, after->sp != before->sp ? "*" : "");

    printf("  ALU   : ");
    if (after->alu_op == ALU_NONE) {
        printf("not used by this instruction\n");
    } else {
        printf("%-4s A = ", isa_info(after->ir)->mnemonic);
        print_bits(after->alu_a, 8);  printf(" (%u) %s ", after->alu_a, alu_symbol(after->alu_op));
        printf("B = ");  print_bits(after->alu_b, 8);  printf(" (%u) -> ", after->alu_b);
        printf("Y = ");  print_bits(after->alu_y, 8);
        printf(" (%u)%s\n", after->alu_y, after->alu_op == ALU_CMP ? "  [discarded]" : "");
    }
    printf("  FLAGS : Z = %d%c  N = %d%c", after->z, changed(after->z != before->z),
           after->n, changed(after->n != before->n));
    printf("     CLOCK: %lu cycles%s\n\n", after->clock, after->halted ? "     >>> CPU HALTED" : "");
}

/* ---- result / summary ---- */

int show_result(const Program *p, const CPU *cpu, const RAM *ram, int instructions)
{
    u8 v = ram->cell[p->result_addr];
    int pass = (cpu->fault == FAULT_NONE && v == p->expected);

    printf("%s\n", LINE);
    printf(" RESULT  %s = RAM[0x%02X] = ", var_name(p, p->result_addr), p->result_addr);
    print_bits(v, 8);
    printf(" = 0x%02X = %u = ", v, v);
    print_ascii(v);
    printf("   expected %u -> %s\n", p->expected, pass ? "PASS" : "FAIL");
    printf("         %d instructions, %lu clock cycles\n", instructions, cpu->clock);
    printf("%s\n\n", LINE);
    return pass;
}

void show_summary(const Program *const *programs, const int *passed, int count)
{
    int i;
    printf("SUMMARY\n");
    for (i = 0; i < count; i++)
        printf("  [%s] %s\n", passed[i] ? "PASS" : "FAIL", programs[i]->title);
}

void show_usage(const char *exe)
{
    printf("usage: %s [all | add | mul | fact | layout | isa]\n", exe);
    printf("  all     architecture + ISA table + all three programs (default)\n");
    printf("  add     Program 1: c = a + b\n");
    printf("  mul     Program 2: c = a * b\n");
    printf("  fact    Program 3: result = factorial(5), every instruction\n");
    printf("  layout  Program 3: the four segments and memory at every CALL\n");
    printf("  isa     architecture + ISA table only\n");
}

/* ---- layout view ---- */

/* single-char version of print_ascii for the narrow column */
static void print_char(u8 c)
{
    printf("%c", (c >= 0x20 && c <= 0x7E) ? c : '.');
}

/* Section [3]: read the code back out of RAM and disassemble it, to show
   the load actually worked. */
void show_loaded_code(const RAM *ram, const Program *p)
{
    int i;

    printf("[3] EXECUTABLE LOADED INTO MEMORY\n");
    printf("    %d bytes copied to the Code segment at 0x%02X, high byte first.\n",
           p->code_len * 2, CODE_START);
    printf("    Each row is read back from RAM and decoded again.\n\n");
    printf("  ADDR  RAM BYTES (binary)  HEX    WORD (oooo aa bb iiiiiiii)  INSTRUCTION\n");
    printf("  ----  ------------------  -----  --------------------------  ----------------\n");
    for (i = 0; i < p->code_len; i++) {
        u8  hi = ram->cell[CODE_START + 2 * i], lo = ram->cell[CODE_START + 2 * i + 1];
        u16 w  = (u16)((hi << 8) | lo);
        printf("  0x%02X  ", CODE_START + 2 * i);
        print_bits(hi, 8);  printf(" ");  print_bits(lo, 8);
        printf("   %02X %02X  ", hi, lo);
        print_fields(w);
        printf("         ");
        disassemble(w);
        printf("\n");
    }
    printf("\n");
}

/* Section [4]: memory map, and what this program has in each part */
void show_segments(const Program *p)
{
    printf("[4] THE FOUR PROGRAM SEGMENTS  (256-byte RAM)\n\n");
    printf("   Address  +----------------------+\n");
    printf("   0x00     | CODE          128 B  |  executable: %d bytes at 0x00-0x%02X\n",
           p->code_len * 2, p->code_len * 2 - 1);
    printf("            |                      |  PC = 0x00 at start\n");
    printf("   0x7F     +----------------------+\n");
    printf("   0x80     | HEAP           64 B  |  dynamic memory (unused here: no malloc)\n");
    printf("   0xBF     +----------------------+\n");
    printf("   0xC0     | STACK          48 B  |  return addresses and saved registers\n");
    printf("            |   v grows downward   |  SP = 0xF0 when empty; PUSH/CALL: SP - 1\n");
    printf("   0xEF     +----------------------+\n");
    printf("   0xF0     | DATA           16 B  |  global variables: %s @ 0x%02X\n",
           var_name(p, p->result_addr), p->result_addr);
    printf("   0xFF     +----------------------+\n\n");
}

/* is RAM[from..to] all zeros? */
static int all_zero(const RAM *ram, int from, int to)
{
    int a;
    for (a = from; a <= to; a++)
        if (ram->cell[a])
            return 0;
    return 1;
}

static void print_rest(const char *seg, const RAM *ram, int from, int to)
{
    if (from > to)
        return;
    printf("          (rest of %s 0x%02X-0x%02X: %s)\n", seg, from, to,
           all_zero(ram, from, to) ? "all zero" : "not shown");
}

/* one byte row (everything up to the ASCII column) */
static void print_byte_row(const char *seg, const RAM *ram, const RAM *prev, int a)
{
    u8 v = ram->cell[a];
    printf("%c %-5s 0x%02X  ", changed(v != prev->cell[a]), seg, a);
    print_bits(v, 8);
    printf("           %02X     ", v);
    print_char(v);
}

#define MEANING_GAP "      "   /* padding before the Meaning column */

/* say which call a stack byte belongs to and what it is */
static void print_stack_meaning(const Layout *lay, const RAM *ram, const Program *p,
                                int a, int sp)
{
    int in_use = (a >= sp);
    u8  v = ram->cell[a];

    if (lay->tag[a] == TAG_NONE)
        return;
    printf(MEANING_GAP);
    if (!in_use)
        printf("(free) old ");
    else
        printf("%s(%u): ", p->func, lay->owner[a]);
    if (lay->tag[a] == TAG_RETURN)
        printf("return address 0x%02X", v);
    else
        printf("saved n = %u", v);
}

/* call is the index of the CALL that just ran, or -1 right after loading
   and -2 at the end */
void show_snapshot(int number, int total, int call, const CPU *cpu, const RAM *ram,
                   const Layout *lay, const Program *p)
{
    int i, a, code_end = CODE_START + p->code_len * 2;
    int sp = cpu->sp;

    printf("%s\n", THIN);
    printf(" SNAPSHOT %d of %d   ", number, total);
    if (call == -1)
        printf("after loading, before the first instruction\n");
    else if (call == -2)
        printf("program end (after HALT)\n");
    else
        printf("after CALL #%d at 0x%02X: %s(%u) starts, depth %d\n", call + 1,
               lay->calls[call].at, p->func, lay->calls[call].arg, lay->calls[call].depth);
    printf("%s\n", THIN);
    printf("  PC=0x%02X  SP=0x%02X  R0=%u  R1=%u  R2=%u  R3=%u  Z=%u N=%u   call depth %d"
           "   instructions %d\n", cpu->pc, sp, cpu->r[0], cpu->r[1], cpu->r[2], cpu->r[3],
           cpu->z, cpu->n, lay->depth, lay->instructions);
    if (number > 1)
        printf("  ('*' = changed since the previous snapshot)\n");
    printf("\n  Seg   Addr  Binary             Hex    ASCII  Meaning\n");
    printf("  ----  ----  -----------------  -----  -----  -------------------------------\n");

    /* code, two bytes per row */
    printf("  CODE  0x00-0x7F  the executable (%d bytes)\n", p->code_len * 2);
    for (i = 0; i < p->code_len; i++) {
        int at = CODE_START + 2 * i;
        u8 hi = ram->cell[at], lo = ram->cell[at + 1];
        int chg = (hi != lay->prev.cell[at] || lo != lay->prev.cell[at + 1]);
        printf("%c Code  0x%02X  ", changed(chg), at);
        print_bits(hi, 8);  printf(" ");  print_bits(lo, 8);
        printf("  %02X %02X  ", hi, lo);
        print_char(hi);  print_char(lo);
        printf("     ");
        a = disassemble((u16)((hi << 8) | lo));
        if (at == cpu->pc) {
            spaces(18 - a);
            printf(cpu->halted ? "<- PC (halted)" : "<- PC (next fetch)");
        }
        printf("\n");
    }
    print_rest("Code", ram, code_end, HEAP_START - 1);

    /* heap (just the first couple of bytes, it's always empty) */
    printf("  HEAP  0x80-0xBF  dynamic memory (this program does not allocate any)\n");
    for (a = HEAP_START; a < HEAP_START + 2; a++) {
        print_byte_row("Heap", ram, &lay->prev, a);
        printf("\n");
    }
    print_rest("Heap", ram, HEAP_START + 2, STACK_START - 1);

    /* stack, from view_start up to 0xEF */
    printf("  STACK 0xC0-0xEF  grows down from 0xF0; ");
    if (sp == SP_EMPTY)
        printf("empty (SP = 0xF0)\n");
    else
        printf("in use 0x%02X-0xEF (%d byte%s)\n", sp, SP_EMPTY - sp,
               SP_EMPTY - sp == 1 ? "" : "s");
    for (a = p->view_start; a < DATA_START; a++) {
        print_byte_row("Stack", ram, &lay->prev, a);
        print_stack_meaning(lay, ram, p, a, sp);
        if (a == sp)
            printf(lay->tag[a] == TAG_NONE ? MEANING_GAP "<- SP" : "  <- SP");
        printf("\n");
    }
    print_rest("Stack", ram, STACK_START, p->view_start - 1);

    /* data */
    printf("  DATA  0xF0-0xFF  global variables\n");
    for (a = DATA_START; a < DATA_START + 2; a++) {
        print_byte_row("Data", ram, &lay->prev, a);
        if (var_name(p, a)[0])
            printf(MEANING_GAP "%s", var_name(p, a));
        printf("\n");
    }
    print_rest("Data", ram, DATA_START + 2, RAM_SIZE - 1);
    printf("\n");
}

int show_layout_summary(const Layout *lay, const CPU *cpu, const RAM *ram,
                        const Program *p)
{
    int i;
    u8 v = ram->cell[p->result_addr];
    int pass = (cpu->fault == FAULT_NONE && v == p->expected);

    printf("%s\n", LINE);
    printf(" SUMMARY\n");
    printf("   Calls and returns\n");
    for (i = 0; i < lay->ncalls; i++) {
        const CallRecord *c = &lay->calls[i];
        printf("     CALL #%d at 0x%02X   %s(%u)   depth %d   returned R0 = %3u",
               i + 1, c->at, p->func, c->arg, c->depth, c->returned);
        printf("%s\n", (i == lay->ncalls - 1) ? "   (base case)" : "");
    }
    printf("   CALL instructions executed : %d\n", lay->ncalls);
    printf("   deepest call depth         : %d\n", lay->max_depth);
    printf("   lowest SP                  : 0x%02X (%d bytes of stack used at most)\n",
           lay->lowest_sp, SP_EMPTY - lay->lowest_sp);
    printf("   instructions executed      : %d (%lu clock cycles)\n",
           lay->instructions, cpu->clock);
    printf("   final SP                   : 0x%02X (%s)\n", cpu->sp,
           cpu->sp == SP_EMPTY ? "stack empty again" : "stack NOT empty");
    printf(" RESULT  %s = RAM[0x%02X] = ", var_name(p, p->result_addr), p->result_addr);
    print_bits(v, 8);
    printf(" = 0x%02X = %u = ", v, v);
    print_ascii(v);
    printf("   expected %u -> %s\n", p->expected, pass ? "PASS" : "FAIL");
    printf("%s\n", LINE);
    return pass;
}
