/*
 * Program 3: recursive factorial, result = factorial(5) = 120
 *
 * Translated by hand to programs/factorial.asm, and from there to the
 * words in src/programs.c (PROGRAM_FACT). On the CPU, n is passed in R0
 * and the return value comes back in R0. result lives at 0xF0.
 * (5! = 120 still fits in 8 bits, 6! wouldn't.)
 *
 * `make check-c` compiles this normally so you can compare the answer.
 */
#include <stdio.h>

unsigned char result;                       /* RAM[0xF0] */

unsigned char factorial(unsigned char n)
{
    if (n == 0)
        return 1;
    return n * factorial(n - 1);
}

int main(void)
{
    result = factorial(5);

    printf("factorial(5) = %u\n", (unsigned)result);   /* only for the native build */
    return 0;
}
