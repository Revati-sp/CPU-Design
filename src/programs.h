/*
 * The demo programs, already translated (by hand) into machine code.
 */
#ifndef PROGRAMS_H
#define PROGRAMS_H

#include "machine.h"

/* a variable in RAM with its starting value */
typedef struct {
    u8          addr;
    u8          value;
    const char *name;
} DataByte;

typedef struct {
    const char  *key;          /* what you type on the command line */
    const char  *title;
    const char  *lang;         /* "C" or "ASSEMBLY" */
    const char  *src_file;
    const char **source;       /* source listing for the printout, ends with 0 */
    const u16   *code;
    const char **meaning;      /* one comment per instruction word */
    int          code_len;
    const DataByte *data;
    int          data_len;
    u8           result_addr;
    u8           expected;
    int          steps;        /* how many instructions it should take */
    u8           view_start;   /* which part of RAM to show on the right side */
    int          view_rows;    /* of the trace, and how many rows */
    const char  *func;         /* name of the recursive function, 0 if none */
} Program;

extern const Program PROGRAM_ADD;
extern const Program PROGRAM_MUL;
extern const Program PROGRAM_FACT;

/* wipe RAM and write the program + data into it over the bus */
void program_load(const Program *p, Bus *bus);

#endif
