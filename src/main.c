/*
 * Simulator entry point.
 *
 *   ./minicpu          architecture, ISA table, then all three programs
 *   ./minicpu add      Program 1 only   (c = a + b)
 *   ./minicpu mul      Program 2 only   (c = a * b)
 *   ./minicpu fact     Program 3 only   (result = factorial(5))
 *   ./minicpu layout   Program 3, showing the memory segments at each CALL
 *   ./minicpu isa      just the architecture and ISA table
 *
 * Each program gets loaded into RAM, we dump RAM, and then clock the CPU
 * one instruction at a time, printing the cycles, registers and RAM as
 * we go.
 */
#include "machine.h"
#include "programs.h"
#include "display.h"

#define MAX_INSTRUCTIONS 1000     /* in case a program loops forever */
#define NUM_PROGRAMS     3

/* strcmp() == 0, without pulling in string.h */
static int same(const char *s, const char *t)
{
    while (*s && *s == *t) {
        s++;
        t++;
    }
    return *s == *t;
}

/* hook RAM up to the bus, load the program and reset the CPU */
static void power_on(const Program *p, RAM *ram, Bus *bus, CPU *cpu)
{
    bus_init(bus, ram);
    program_load(p, bus);
    cpu_reset(cpu, bus);
}

/* Tick the clock until the current instruction finishes (normally 4 ticks,
   fewer if it faults). cycles[] gets a snapshot after each tick. */
static int run_instruction(CPU *cpu, Snapshot *cycles)
{
    int count = 0;
    do {
        Phase ran = cpu_clock_tick(cpu);
        take_snapshot(&cycles[count], cpu, ran);
        count++;
    } while (cpu->phase != PHASE_FETCH_HI && !cpu->halted);
    return count;
}

/* Run one program with the full trace. Returns 1 if it got the right answer. */
static int run_program(const Program *p)
{
    RAM ram;
    Bus bus;
    CPU cpu;
    Snapshot before, cycles[CYCLES_PER_INSTRUCTION];
    int i, count, written, instructions = 0;

    power_on(p, &ram, &bus, &cpu);
    show_program(p);
    show_ram("[3] RAM AFTER LOADING  (before execution)", &ram, -1, cpu.sp, p);
    show_execution_header();

    while (!cpu.halted && instructions < MAX_INSTRUCTIONS) {
        take_snapshot(&before, &cpu, cpu.phase);
        count = run_instruction(&cpu, cycles);
        instructions++;

        /* RAM can only change on a bus write, so look for one to mark with * */
        written = -1;
        for (i = 0; i < count; i++)
            if (cycles[i].bus_control == BUS_WRITE)
                written = cycles[i].bus_address;

        show_instruction(instructions, cycles, count, &before);
        show_ram("RAM after this instruction", &ram, written, cpu.sp, p);
    }
    return show_result(p, &cpu, &ram, instructions);
}

/* ---- layout view ---- */

static void copy_ram(RAM *to, const RAM *from)
{
    int i;
    for (i = 0; i < RAM_SIZE; i++)
        to->cell[i] = from->cell[i];
}

/* Dry run with no output, just to count the CALLs (for "snapshot N of M"). */
static int count_calls(const Program *p)
{
    RAM ram;
    Bus bus;
    CPU cpu;
    Snapshot cycles[CYCLES_PER_INSTRUCTION];
    int calls = 0, steps = 0;

    power_on(p, &ram, &bus, &cpu);
    while (!cpu.halted && steps++ < MAX_INSTRUCTIONS) {
        run_instruction(&cpu, cycles);
        if (cpu.opcode == OP_STACK && cpu.rb == STK_CALL && !cpu.halted)
            calls++;
    }
    return calls;
}

/* Keep track of what each stack byte is, so the display can label it. */
static void track_stack(Layout *lay, const CPU *cpu, u8 instr_addr)
{
    int i;

    if (cpu->opcode != OP_STACK || cpu->fault != FAULT_NONE)
        return;
    if (cpu->sp < lay->lowest_sp)
        lay->lowest_sp = cpu->sp;

    switch (cpu->rb) {
    case STK_CALL:                   /* R0 is the argument n */
        if (lay->ncalls == MAX_CALLS)
            return;
        i = lay->ncalls++;
        lay->calls[i].at       = instr_addr;
        lay->calls[i].arg      = cpu->r[0];
        lay->calls[i].depth    = lay->depth + 1;
        lay->calls[i].returned = 0;
        lay->open[lay->depth++] = i;
        if (lay->depth > lay->max_depth)
            lay->max_depth = lay->depth;
        lay->tag[cpu->sp]   = TAG_RETURN;
        lay->owner[cpu->sp] = cpu->r[0];
        break;
    case STK_PUSH:                   /* belongs to whichever call is running */
        lay->tag[cpu->sp]   = TAG_SAVED;
        lay->owner[cpu->sp] = lay->depth ? lay->calls[lay->open[lay->depth - 1]].arg : 0;
        break;
    case STK_RET:                    /* return value is in R0 */
        if (lay->depth > 0)
            lay->calls[lay->open[--lay->depth]].returned = cpu->r[0];
        break;
    }
}

/* Print memory after loading, after every CALL, and once more at the end. */
static int run_layout(const Program *p)
{
    RAM ram;
    Bus bus;
    CPU cpu;
    Layout lay;
    Snapshot cycles[CYCLES_PER_INSTRUCTION];
    int i, snapshot = 1;
    int total = count_calls(p) + 2;          /* +2 for the first and last snapshot */

    power_on(p, &ram, &bus, &cpu);
    for (i = 0; i < RAM_SIZE; i++)
        lay.tag[i] = lay.owner[i] = 0;
    lay.ncalls = lay.depth = lay.max_depth = lay.instructions = 0;
    lay.lowest_sp = cpu.sp;
    copy_ram(&lay.prev, &ram);

    show_program(p);
    show_loaded_code(&ram, p);
    show_segments(p);
    show_snapshot(snapshot++, total, -1, &cpu, &ram, &lay, p);

    while (!cpu.halted && lay.instructions < MAX_INSTRUCTIONS) {
        u8 instr_addr = cpu.pc;
        run_instruction(&cpu, cycles);
        lay.instructions++;
        track_stack(&lay, &cpu, instr_addr);
        if (cpu.opcode == OP_STACK && cpu.rb == STK_CALL && !cpu.halted) {
            show_snapshot(snapshot++, total, lay.ncalls - 1, &cpu, &ram, &lay, p);
            copy_ram(&lay.prev, &ram);
        }
    }
    show_snapshot(snapshot, total, -2, &cpu, &ram, &lay, p);
    return show_layout_summary(&lay, &cpu, &ram, p);
}

int main(int argc, char **argv)
{
    const Program *all[NUM_PROGRAMS];
    int passed[NUM_PROGRAMS];
    int i, ok = 1;
    const char *mode = (argc > 1) ? argv[1] : "all";

    all[0] = &PROGRAM_ADD;
    all[1] = &PROGRAM_MUL;
    all[2] = &PROGRAM_FACT;

    if (same(mode, "all") || same(mode, "isa")) {
        show_architecture();
        show_isa_table();
        if (same(mode, "isa"))
            return 0;
        for (i = 0; i < NUM_PROGRAMS; i++) {
            passed[i] = run_program(all[i]);
            ok = ok && passed[i];
        }
        show_summary(all, passed, NUM_PROGRAMS);
        return ok ? 0 : 1;
    }
    if (same(mode, "layout"))
        return run_layout(&PROGRAM_FACT) ? 0 : 1;
    for (i = 0; i < NUM_PROGRAMS; i++)
        if (same(mode, all[i]->key))
            return run_program(all[i]) ? 0 : 1;

    show_usage(argv[0]);
    return 2;
}
