/*
 * Program 1: c = a + b  (40 + 25 = 65)
 *
 * The hand-translated version is PROGRAM_ADD in src/programs.c.
 * On MiniCPU-8 the variables sit at a = 0xF0, b = 0xF1, c = 0xF2.
 * Using unsigned char since the CPU is 8-bit.
 *
 * `make check-c` compiles this normally so you can compare the answer.
 */
#include <stdio.h>

unsigned char a = 40;           /* RAM[0xF0] */
unsigned char b = 25;           /* RAM[0xF1] */
unsigned char c;                /* RAM[0xF2] */

int main(void)
{
    c = a + b;                  /* LOAD R0,[a]  LOAD R1,[b]  ADD R0,R1  STORE R0,[c] */

    printf("c = %u\n", (unsigned)c);
    return 0;
}
