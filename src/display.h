/*
 * Everything that prints. Nothing outside display.c calls printf.
 */
#ifndef DISPLAY_H
#define DISPLAY_H

#include "machine.h"
#include "programs.h"

/*
 * Copy of the CPU and bus state right after a clock cycle. We keep one
 * from before the instruction too, so the trace can mark what changed.
 */
typedef struct {
    Phase         phase;                      /* which phase this cycle was */
    BusControl    bus_control;
    u8            bus_address, bus_data;
    u8            pc, sp, mar, mdr;
    u16           ir;
    u8            r[NUM_REGS];
    u8            z, n;
    AluOp         alu_op;
    u8            alu_a, alu_b, alu_y;
    u8            opcode, ra, rb, imm;
    unsigned long clock;
    int           halted;
    Fault         fault;
} Snapshot;

void take_snapshot(Snapshot *s, const CPU *cpu, Phase phase);

/*
 * Extra info for "./minicpu layout". main.c updates it while the program
 * runs so we can label stack bytes and print the call summary at the end.
 * This is only for the printout, the CPU doesn't use it.
 */
#define MAX_CALLS 32

typedef enum { TAG_NONE, TAG_RETURN, TAG_SAVED } TagKind;

typedef struct {
    u8  at;          /* where the CALL is */
    u8  arg;         /* n, i.e. R0 at the time of the call */
    int depth;       /* 1 for the first call */
    u8  returned;    /* R0 when it returned */
} CallRecord;

typedef struct {
    u8         tag[RAM_SIZE];     /* what kind of value each stack byte holds */
    u8         owner[RAM_SIZE];   /* which call (by n) pushed it */
    CallRecord calls[MAX_CALLS];
    int        ncalls;
    int        open[MAX_CALLS];   /* indexes into calls[] that haven't returned */
    int        depth;
    int        max_depth;
    u8         lowest_sp;
    int        instructions;
    RAM        prev;              /* RAM as of the last snapshot, for the * marks */
} Layout;

void show_architecture(void);
void show_isa_table(void);
void show_program(const Program *p);
void show_ram(const char *title, const RAM *ram, int changed_addr, int sp, const Program *p);
void show_execution_header(void);
void show_instruction(int number, const Snapshot *cycles, int count,
                      const Snapshot *before);
int  show_result(const Program *p, const CPU *cpu, const RAM *ram, int instructions);
void show_summary(const Program *const *programs, const int *passed, int count);
void show_usage(const char *exe);

/* used by the layout view */
void show_loaded_code(const RAM *ram, const Program *p);
void show_segments(const Program *p);
void show_snapshot(int number, int total, int call, const CPU *cpu, const RAM *ram,
                   const Layout *lay, const Program *p);
int  show_layout_summary(const Layout *lay, const CPU *cpu, const RAM *ram,
                         const Program *p);

#endif
