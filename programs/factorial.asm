; Program 3: recursive factorial, result = factorial(5) = 120
;
; This is programs/factorial.c translated by hand. The encoded words are
; in src/programs.c (PROGRAM_FACT).
; Convention: argument in R0, return value in R0. result is at 0xF0.

main:                                   ; int main(void)
        LDI   R0, 5             ; 0x00    n = 5
        CALL  factorial         ; 0x02    R0 = factorial(5)
        STORE R0, [0xF0]        ; 0x04    result = R0
        HALT                    ; 0x06    return 0;

factorial:                              ; factorial(n), n in R0
        LDI   R1, 0             ; 0x08    if (n == 0)
        CMP   R0, R1            ; 0x0A
        JZ    base_case         ; 0x0C
        PUSH  R0                ; 0x0E    save n, the recursive call clobbers R0
        DEC   R0                ; 0x10    n - 1
        CALL  factorial         ; 0x12    R0 = factorial(n - 1)
        POP   R1                ; 0x14    R1 = saved n
        MUL   R0, R1            ; 0x16    R0 = factorial(n - 1) * n
        RET                     ; 0x18    return n * factorial(n - 1);

base_case:
        LDI   R0, 1             ; 0x1A    return 1;
        RET                     ; 0x1C
