#include <string.h>

#include "opcode_table.h"

/* opcode/funct numbers  */
static const OpcodeEntry OPCODE_TABLE[] = {
    { "add",   0,  1, INSTR_R },
    { "sub",   0,  2, INSTR_R },
    { "and",   0,  3, INSTR_R },
    { "or",    0,  4, INSTR_R },
    { "nor",   0,  5, INSTR_R },
    { "move",  1,  1, INSTR_R },
    { "mvhi",  1,  2, INSTR_R },
    { "mvlo",  1,  3, INSTR_R },
    { "addi", 10, -1, INSTR_I },
    { "subi", 11, -1, INSTR_I },
    { "andi", 12, -1, INSTR_I },
    { "ori",  13, -1, INSTR_I },
    { "nori", 14, -1, INSTR_I },
    { "bne",  15, -1, INSTR_I },
    { "beq",  16, -1, INSTR_I },
    { "blt",  17, -1, INSTR_I },
    { "bgt",  18, -1, INSTR_I },
    { "lb",   19, -1, INSTR_I },
    { "sb",   20, -1, INSTR_I },
    { "lw",   21, -1, INSTR_I },
    { "sw",   22, -1, INSTR_I },
    { "lh",   23, -1, INSTR_I },
    { "sh",   24, -1, INSTR_I },
    { "jmp",  30, -1, INSTR_J },
    { "la",   31, -1, INSTR_J },
    { "call", 32, -1, INSTR_J },
    { "hlt",  63, -1, INSTR_J }
};

#define OPCODE_TABLE_SIZE (sizeof(OPCODE_TABLE) / sizeof(OPCODE_TABLE[0]))

const OpcodeEntry *opcode_lookup(const char *name) {
    size_t i;
    for (i = 0; i < OPCODE_TABLE_SIZE; i++) {
        if (strcmp(OPCODE_TABLE[i].name, name) == 0) {
            return &OPCODE_TABLE[i];
        }
    }
    return NULL;
}
