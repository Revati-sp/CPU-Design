; Program 2: c = a * b  (8 * 9 = 72)
;
; Written straight in assembly, no C version. Encoded by hand into
; PROGRAM_MUL in src/programs.c (format oooo aa bb iiiiiiii).
;
; Data loaded before it runs:
;     0xF0  a = 8
;     0xF1  b = 9
;     0xF2  c = 0    (answer goes here)

        LOAD  R0, [0xF0]        ; 0x00  R0 <- a
        LOAD  R1, [0xF1]        ; 0x02  R1 <- b
        MUL   R0, R1            ; 0x04  R0 <- R0 * R1  (sets Z, N)
        STORE R0, [0xF2]        ; 0x06  c  <- R0
        HALT                    ; 0x08  stop the clock
