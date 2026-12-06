/*
 * RAM, bus, ALU and CPU. Each call to cpu_clock_tick() is one clock cycle:
 *
 *   cycle 1  FETCH (hi)  MAR <- PC, MDR <- RAM[MAR] (bus READ), IR[15:8] <- MDR, PC++
 *   cycle 2  FETCH (lo)  MAR <- PC, MDR <- RAM[MAR] (bus READ), IR[7:0]  <- MDR, PC++
 *   cycle 3  DECODE      split IR into opcode, ra, rb, imm8 and check it's legal
 *   cycle 4  EXECUTE     ALU op, memory access, or a PC change
 *
 * Stack is at 0xC0-0xEF and grows downward. PUSH/CALL decrement SP and
 * then write; POP/RET read and then increment. Empty stack means SP = 0xF0.
 *
 * Deliberately no library calls in here, it's all plain C.
 */
#include "machine.h"

/* ---- RAM ---- */

void ram_clear(RAM *ram)
{
    int i;
    for (i = 0; i < RAM_SIZE; i++)
        ram->cell[i] = 0;
}

/* ---- bus ---- */

void bus_init(Bus *bus, RAM *ram)
{
    bus->ram = ram;
    bus_idle(bus);
}

/* nothing happening on the bus */
void bus_idle(Bus *bus)
{
    bus->address = 0;
    bus->data    = 0;
    bus->control = BUS_IDLE;
}

/* read: address goes out, RAM puts the byte on the data lines */
u8 bus_read(Bus *bus, u8 address)
{
    bus->address = address;
    bus->control = BUS_READ;
    bus->data    = bus->ram->cell[address];
    return bus->data;
}

/* write: address and data go out together and RAM latches the byte */
void bus_write(Bus *bus, u8 address, u8 data)
{
    bus->address = address;
    bus->control = BUS_WRITE;
    bus->data    = data;
    bus->ram->cell[address] = data;
}

/* ---- ALU ---- */

u8 alu_compute(ALU *alu, AluOp op, u8 a, u8 b)
{
    unsigned int y;              /* computed wide, truncated below */

    switch (op) {
    case ALU_ADD: y = a + b;  break;
    case ALU_SUB: y = a - b;  break;
    case ALU_MUL: y = a * b;  break;
    case ALU_INC: y = a + 1;  break;
    case ALU_DEC: y = a - 1;  break;
    case ALU_CMP: y = a - b;  break;   /* same as SUB, caller just ignores y */
    default:      y = 0;      break;
    }

    alu->op = op;
    alu->a  = a;
    alu->b  = b;
    alu->y  = (u8)(y & 0xFF);          /* keep the low 8 bits */
    alu->z  = (alu->y == 0);
    alu->n  = (alu->y >> 7) & 1;       /* sign bit */
    return alu->y;
}

/* ---- CPU ---- */

void cpu_reset(CPU *cpu, Bus *bus)
{
    int i;
    cpu->pc = CODE_START;  cpu->sp = SP_EMPTY;
    cpu->ir = 0;  cpu->mar = 0;  cpu->mdr = 0;
    for (i = 0; i < NUM_REGS; i++)
        cpu->r[i] = 0;
    cpu->z = 0;   cpu->n = 0;
    cpu->alu.op = ALU_NONE;
    cpu->alu.a = cpu->alu.b = cpu->alu.y = cpu->alu.z = cpu->alu.n = 0;
    cpu->phase  = PHASE_FETCH_HI;
    cpu->opcode = cpu->ra = cpu->rb = cpu->imm = 0;
    cpu->clock  = 0;
    cpu->halted = 0;
    cpu->fault  = FAULT_NONE;
    cpu->bus    = bus;
}

/* something illegal happened, stop the machine */
static void cpu_fault(CPU *cpu, Fault f)
{
    cpu->fault  = f;
    cpu->halted = 1;
}

/* Ra <- Ra op Rb, then copy the ALU flags into Z/N.
   INC and DEC are done as +1 / -1 so they go through the ALU too. */
static void execute_alu(CPU *cpu, AluOp op, int write_back)
{
    u8 b = (op == ALU_INC || op == ALU_DEC) ? 1 : cpu->r[cpu->rb];
    u8 y = alu_compute(&cpu->alu, op, cpu->r[cpu->ra], b);

    if (write_back)                    /* false for CMP */
        cpu->r[cpu->ra] = y;
    cpu->z = cpu->alu.z;
    cpu->n = cpu->alu.n;
}

/* used by PUSH and CALL: decrement SP, then write the byte there */
static void stack_push(CPU *cpu, u8 value)
{
    if (cpu->sp == STACK_START) {            /* one more would land in the heap */
        cpu_fault(cpu, FAULT_STACK_OVERFLOW);
        return;
    }
    cpu->sp--;
    cpu->mar = cpu->sp;
    cpu->mdr = value;
    bus_write(cpu->bus, cpu->mar, cpu->mdr);
}

/* used by POP and RET: read the top byte, then increment SP */
static u8 stack_pop(CPU *cpu)
{
    if (cpu->sp == SP_EMPTY) {
        cpu_fault(cpu, FAULT_STACK_UNDERFLOW);
        return 0;
    }
    cpu->mar = cpu->sp;
    cpu->mdr = bus_read(cpu->bus, cpu->mar);
    cpu->sp++;
    return cpu->mdr;
}

/* opcode 1110 - rb tells us which stack op */
static void execute_stack(CPU *cpu)
{
    u8 value;

    switch (cpu->rb) {
    case STK_PUSH: stack_push(cpu, cpu->r[cpu->ra]);          break;
    case STK_POP:  value = stack_pop(cpu);
                   if (!cpu->halted)
                       cpu->r[cpu->ra] = value;
                   break;
    case STK_CALL: stack_push(cpu, cpu->pc);                  /* PC already points past the CALL */
                   if (!cpu->halted)
                       cpu->pc = cpu->imm;
                   break;
    case STK_RET:  value = stack_pop(cpu);
                   if (!cpu->halted)
                       cpu->pc = value;
                   break;
    }
}

/* cycle 4 */
static void execute(CPU *cpu)
{
    Bus *bus = cpu->bus;
    u8 ra = cpu->ra;

    switch (cpu->opcode) {
    case OP_NOP:                                              break;
    case OP_LDI:   cpu->r[ra] = cpu->imm;                     break;
    case OP_LOAD:  cpu->mar = cpu->imm;
                   cpu->mdr = bus_read(bus, cpu->mar);
                   cpu->r[ra] = cpu->mdr;
                   break;
    case OP_STORE: cpu->mar = cpu->imm;
                   cpu->mdr = cpu->r[ra];
                   bus_write(bus, cpu->mar, cpu->mdr);
                   break;
    case OP_MOV:   cpu->r[ra] = cpu->r[cpu->rb];              break;
    case OP_ADD:   execute_alu(cpu, ALU_ADD, 1);              break;
    case OP_SUB:   execute_alu(cpu, ALU_SUB, 1);              break;
    case OP_MUL:   execute_alu(cpu, ALU_MUL, 1);              break;
    case OP_INC:   execute_alu(cpu, ALU_INC, 1);              break;
    case OP_DEC:   execute_alu(cpu, ALU_DEC, 1);              break;
    case OP_CMP:   execute_alu(cpu, ALU_CMP, 0);              break;
    case OP_JMP:   cpu->pc = cpu->imm;                        break;
    case OP_JZ:    if (cpu->z)  cpu->pc = cpu->imm;           break;
    case OP_JNZ:   if (!cpu->z) cpu->pc = cpu->imm;           break;
    case OP_STACK: execute_stack(cpu);                        break;
    case OP_HALT:  cpu->pc = (u8)(cpu->pc - 2);               /* back up so PC shows the HALT */
                   cpu->halted = 1;
                   break;
    }
}

/* Advance the CPU by one clock cycle and return which phase that was. */
Phase cpu_clock_tick(CPU *cpu)
{
    Phase now = cpu->phase;

    if (cpu->halted)
        return now;

    bus_idle(cpu->bus);                 /* cleared every cycle so the trace only shows real traffic */
    cpu->clock++;

    switch (now) {
    case PHASE_FETCH_HI:
        if (cpu->pc & 1) {              /* a jump to an odd address */
            cpu_fault(cpu, FAULT_BAD_PC);
            break;
        }
        cpu->alu.op = ALU_NONE;         /* so the display doesn't show the last instruction's ALU op */
        cpu->mar = cpu->pc;
        cpu->mdr = bus_read(cpu->bus, cpu->mar);
        cpu->ir  = (u16)(cpu->mdr << 8);            /* top half */
        cpu->pc++;
        cpu->phase = PHASE_FETCH_LO;
        break;

    case PHASE_FETCH_LO:
        cpu->mar = cpu->pc;
        cpu->mdr = bus_read(cpu->bus, cpu->mar);
        cpu->ir  = (u16)(cpu->ir | cpu->mdr);       /* bottom half */
        cpu->pc++;
        cpu->phase = PHASE_DECODE;
        break;

    case PHASE_DECODE:
        cpu->opcode = OPCODE(cpu->ir);
        cpu->ra     = RA(cpu->ir);
        cpu->rb     = RB(cpu->ir);
        cpu->imm    = IMM(cpu->ir);
        if (!isa_valid(cpu->ir))
            cpu_fault(cpu, FAULT_RESERVED_BITS);
        cpu->phase = PHASE_EXECUTE;
        break;

    case PHASE_EXECUTE:
        execute(cpu);
        cpu->phase = PHASE_FETCH_HI;
        break;
    }
    return now;
}
