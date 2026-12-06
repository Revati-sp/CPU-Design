# MiniCPU-8

**CMPE-220 – Systems Software** · Instructor: Prof. Ishie Eswar
**Team:** Revati Dharmadhikari, Renuka Patwari, Atharva Mokashi

A simulator, written in C, for an 8-bit CPU we designed with our own 16-bit
instruction set. The CPU reaches RAM only through a simulated bus, and the
simulator runs one clock cycle at a time (fetch, fetch, decode, execute).
After every instruction it prints the clock cycles, the bus, all registers,
the ALU, the flags, and RAM in binary, hex and ASCII.

RAM is split into four program segments (Code, Heap, Stack, Data), and the
CPU has a stack pointer and PUSH / POP / CALL / RET, so it runs a recursive
C function. `./minicpu layout` shows all four segments after loading, after
every CALL and at the end.

| Program | Written in | Source | Result |
|---------|------------|--------|--------|
| 1: add two numbers | C | `c = a + b;` (40 + 25) | RAM[0xF2] = `01000001` = 0x41 = **65** = `'A'` |
| 2: multiply two numbers | assembly | `MUL R0, R1` (8 × 9) | RAM[0xF2] = `01001000` = 0x48 = **72** = `'H'` |
| 3: recursive factorial | C | `result = factorial(5);` | RAM[0xF0] = `01111000` = 0x78 = **120** = `'x'` |

Programs 1 and 3 were written in C and translated by hand into assembly, then
into binary. Program 2 was written directly in assembly and encoded by hand
into binary. The binary words sit in [src/programs.c](src/programs.c) and are loaded
into RAM before the program runs.

Reports (diagrams, ISA table, traces, team contributions):
[docs/CPU_Design_Report.pdf](docs/CPU_Design_Report.pdf) and
[docs/Program_Layout_Report.pdf](docs/Program_Layout_Report.pdf)

## Requirements

- A C compiler: GCC or Clang (on macOS run `xcode-select --install` once).
  The binary constants such as `0b0010` need GCC or Clang.
- `make` (optional: see "Without make" below).

The code uses no library functions except `printf`, as the assignment requires.

## Compile and Run

```bash
make            # builds ./minicpu
./minicpu       # architecture, ISA table, all three programs, summary
./minicpu layout   # recursive factorial: the four segments at every CALL
```

The run ends with:

```text
SUMMARY
  [PASS] ADD two numbers  (c = a + b)
  [PASS] MULTIPLY two numbers  (c = a * b)
  [PASS] RECURSIVE FACTORIAL  (result = factorial(5))
```

### Without make

```bash
cc -std=c99 src/*.c -o minicpu
./minicpu
```

## Commands

| Command | What it does |
|---------|--------------|
| `./minicpu` | architecture diagram, ISA table, all three programs, PASS/FAIL summary |
| `./minicpu add` | Program 1 only |
| `./minicpu mul` | Program 2 only |
| `./minicpu fact` | Program 3 only, every instruction (54 instructions) |
| `./minicpu layout` | Program 3: the four segments after loading, after each of the 6 CALLs, and at the end |
| `./minicpu isa` | architecture diagram and ISA table only |
| `make test` | run the automated tests (85 checks) |
| `make check-c` | compile and run the C programs natively (prints `c = 65` and `factorial(5) = 120`) |
| `make traces` | save the output to `output/` |
| `make zip` | build the submission zip `MiniCPU-8.zip` |
| `make clean` | remove build files |

Tip: `./minicpu layout | less` lets you scroll through the output.

## How to Read the Output

For each instruction the simulator prints:

```text
 INSTRUCTION 3 | PC = 0x04 | IR = 0101 00 01 00000000 = 0x5100 | ADD   R0, R1
  CLK  PHASE    BUS: CTRL   ADDR  DATA   MICRO-OPERATIONS
  009  FETCH         READ   0x04  0x51   MAR<-PC, MDR<-RAM[MAR], IR[15:8]<-MDR, PC<-PC+1
  010  FETCH         READ   0x05  0x00   MAR<-PC, MDR<-RAM[MAR], IR[7:0]<-MDR,  PC<-PC+1
  011  DECODE        IDLE   ----  ----   opcode=0101 (ADD)  ra=00  rb=01  imm8=00000000
  012  EXECUTE       IDLE   ----  ----   ALU: R0 <- R0 + R1; update Z N

  CPU STATE after this instruction
  SPECIAL-PURPOSE REGISTERS               GENERAL-PURPOSE REGISTERS (bin, hex, dec)
    PC  = 00000110         0x06*          R0 = 01000001  0x41   65*
    IR  = 0101000100000000 0x5100*        R1 = 00011001  0x19   25
    MAR = 00000101         0x05*          R2 = 00000000  0x00    0
    MDR = 00000000         0x00*          R3 = 00000000  0x00    0
    SP  = 11110000         0xF0
  ALU   : ADD  A = 00101000 (40) + B = 00011001 (25) -> Y = 01000001 (65)
  FLAGS : Z = 0   N = 0      CLOCK: 12 cycles
```

This is followed by the RAM block (code area and data area) in binary, hex
and ASCII. A `*` marks a value the instruction changed. For Program 3 the
right column also shows the stack, with `<- SP` at the top byte.

`./minicpu layout` prints one snapshot per CALL instead:

```text
 SNAPSHOT 3 of 8   after CALL #2 at 0x12: factorial(4) starts, depth 2
  ...
  STACK 0xC0-0xEF  grows down from 0xF0; in use 0xED-0xEF (3 bytes)
* Stack 0xED  00010100           14     .      factorial(4): return address 0x14  <- SP
* Stack 0xEE  00000101           05     .      factorial(5): saved n = 5
  Stack 0xEF  00000100           04     .      factorial(5): return address 0x04
```

A `*` there marks a byte that changed since the previous snapshot.

## Project Structure

```text
.
├── README.md
├── Makefile
├── src/
│   ├── isa.h / isa.c            ISA: opcodes, instruction format, instruction table
│   ├── machine.h / machine.c    hardware: RAM, bus, ALU, CPU, clock (fetch-decode-execute)
│   ├── programs.h / programs.c  hand-encoded binary of both programs + loader
│   ├── display.h / display.c    all printing (the only file that uses printf)
│   └── main.c                   command line; runs the clock, prints each instruction
├── programs/
│   ├── add.c                    Program 1 in C
│   ├── multiply.asm             Program 2 in assembly
│   ├── factorial.c              Program 3 in C (recursive)
│   └── factorial.asm            Program 3 hand-translated to assembly
├── tests/
│   └── test_cpu.c               automated tests (make test)
├── output/                      saved simulator output (make traces)
└── docs/
    ├── CPU_Design_Report.pdf        report 1: CPU design
    └── Program_Layout_Report.pdf    report 2: program layout and execution
```

## Instruction Set

Each instruction is one 16-bit word, stored high byte first:
`[15:12] opcode | [11:10] ra | [9:8] rb | [7:0] imm8/addr8`.
Fields an instruction does not use must be 0, or the CPU stops with a fault.
Opcode `0xE` is the stack group: bits 9..8 pick PUSH, POP, CALL or RET.

| Mnemonic | Opcode | Encoding | Operation | Flags |
|----------|--------|----------|-----------|-------|
| `NOP` | 0x0 | `0000 00 00 00000000` | no operation | - |
| `LDI` | 0x1 | `0001 aa 00 iiiiiiii` | Ra ← imm8 | - |
| `LOAD` | 0x2 | `0010 aa 00 dddddddd` | Ra ← RAM[addr] | - |
| `STORE` | 0x3 | `0011 aa 00 dddddddd` | RAM[addr] ← Ra | - |
| `MOV` | 0x4 | `0100 aa bb 00000000` | Ra ← Rb | - |
| `ADD` | 0x5 | `0101 aa bb 00000000` | Ra ← Ra + Rb | Z N |
| `SUB` | 0x6 | `0110 aa bb 00000000` | Ra ← Ra − Rb | Z N |
| `MUL` | 0x7 | `0111 aa bb 00000000` | Ra ← Ra × Rb (low 8 bits) | Z N |
| `INC` | 0x8 | `1000 aa 00 00000000` | Ra ← Ra + 1 | Z N |
| `DEC` | 0x9 | `1001 aa 00 00000000` | Ra ← Ra − 1 | Z N |
| `CMP` | 0xA | `1010 aa bb 00000000` | Ra − Rb, flags only | Z N |
| `JMP` | 0xB | `1011 00 00 dddddddd` | PC ← addr | - |
| `JZ` | 0xC | `1100 00 00 dddddddd` | if Z = 1: PC ← addr | - |
| `JNZ` | 0xD | `1101 00 00 dddddddd` | if Z = 0: PC ← addr | - |
| `PUSH` | 0xE | `1110 aa 00 00000000` | SP ← SP − 1; RAM[SP] ← Ra | - |
| `POP` | 0xE | `1110 aa 01 00000000` | Ra ← RAM[SP]; SP ← SP + 1 | - |
| `CALL` | 0xE | `1110 00 10 dddddddd` | SP ← SP − 1; RAM[SP] ← PC; PC ← addr | - |
| `RET` | 0xE | `1110 00 11 00000000` | PC ← RAM[SP]; SP ← SP + 1 | - |
| `HALT` | 0xF | `1111 00 00 00000000` | stop the clock | - |

Registers: `00` = R0, `01` = R1, `10` = R2, `11` = R3.
Z = 1 when the result is 0; N = bit 7 of the result. Arithmetic wraps modulo 256.
The stack grows down from 0xF0. PUSH or CALL with SP = 0xC0 (stack full), and
POP or RET with SP = 0xF0 (stack empty), stop the CPU with a fault.

## Memory Map: the Four Program Segments

| Address | Segment | Size | Contents |
|---------|---------|------|----------|
| `0x00–0x7F` | Code | 128 B | the program; PC = 0x00 at start (Programs 1–2 use `0x00–0x09`, Program 3 uses `0x00–0x1D`) |
| `0x80–0xBF` | Heap | 64 B | dynamic memory (no program allocates any) |
| `0xC0–0xEF` | Stack | 48 B | return addresses and saved registers; grows down, SP = 0xF0 when empty |
| `0xF0–0xFF` | Data | 16 B | globals: Programs 1–2 `a` = 0xF0, `b` = 0xF1, `c` = 0xF2; Program 3 `result` = 0xF0 |

## Team Contributions

| Member | Area | Contribution |
|--------|------|--------------|
| Revati Dharmadhikari | ISA, ALU, Programs 1 & 3 | Designed the instruction format and opcode map (`src/isa.h`, `src/isa.c`), including the stack group (opcode 1110: PUSH, POP, CALL, RET, `isa_info()`), and wrote the ALU with Z/N flags (`alu_compute()`). Wrote Program 1 (`programs/add.c`) and the recursive Program 3 (`programs/factorial.c`, `programs/factorial.asm`) and their hand translations. Wrote the automated tests (`tests/test_cpu.c`), including the stack tests. |
| Renuka Patwari | RAM, bus, stack & Program 2 | Wrote the RAM, the system bus and the program loader (`bus_read()`, `bus_write()`, `program_load()`), and split RAM into the Code, Heap, Stack and Data segments (`src/machine.h`). Wrote the stack hardware: SP and `stack_push()` / `stack_pop()` with the overflow and underflow faults. Wrote Program 2 (`programs/multiply.asm`), the hand-encoded binary of Programs 2 and 3, and the RAM displays (`show_ram()`, `show_loaded_code()`). |
| Atharva Mokashi | CPU, clock & views | Wrote the CPU control unit and clock: fetch-decode-execute, instruction execution and fault checks (`cpu_clock_tick()`, `execute()`, `execute_stack()`). Wrote the per-cycle trace (`show_instruction()`) and the layout view that shows the four segments at every CALL (`run_layout()`, `track_stack()`, `show_snapshot()`, `show_layout_summary()`). Wrote `src/main.c`, the Makefile and this README. |
