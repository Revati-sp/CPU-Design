/*
 * programs.h -- demo programs, hand-translated into MiniCPU-8 binary.
 * Program 1 is written in C, Program 2 directly in assembly.
 */
#ifndef PROGRAMS_H
#define PROGRAMS_H

#include "machine.h"

/* One initialised data byte (a variable living in RAM). */
typedef struct {
    u8          addr;    /* RAM address              */
    u8          value;   /* initial value            */
    const char *name;    /* variable name            */
} DataByte;

typedef struct {
    const char  *key;          /* command-line name, e.g. "add"            */
    const char  *title;        /* e.g. "ADD two numbers"                   */
    const char  *lang;         /* source language: "C" or "ASSEMBLY"       */
    const char  *src_file;     /* path of the original source program      */
    const char **source;       /* source lines shown in the trace (NULL-ended) */
    const u16   *code;         /* hand-encoded instruction words           */
    const char **meaning;      /* meaning of each instruction              */
    int          code_len;     /* number of instruction words              */
    const DataByte *data;      /* initialised variables                    */
    int          data_len;
    u8           result_addr;  /* where the answer is stored               */
    u8           expected;     /* answer the program should give           */
} Program;

extern const Program PROGRAM_ADD;
extern const Program PROGRAM_MUL;

/* Clear RAM, then write the program's bytes and data into RAM via the bus. */
void program_load(const Program *p, Bus *bus);

#endif
