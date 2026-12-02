; Program 2 -- multiply two numbers:  c = a * b  (8 * 9 = 72)
;
; Written directly in MiniCPU-8 assembly, then encoded BY HAND into the
; 16-bit binary words in src/programs.c (PROGRAM_MUL).
; Word format: oooo aa bb iiiiiiii  (opcode, ra, rb, imm8/addr8).
;
; Data, loaded into RAM before the run:
;     0xF0  a = 8
;     0xF1  b = 9
;     0xF2  c = 0    (result)

        LOAD  R0, [0xF0]        ; 0x00  R0 <- a
        LOAD  R1, [0xF1]        ; 0x02  R1 <- b
        MUL   R0, R1            ; 0x04  R0 <- R0 * R1  (sets Z, N)
        STORE R0, [0xF2]        ; 0x06  c  <- R0
        HALT                    ; 0x08  stop the clock
