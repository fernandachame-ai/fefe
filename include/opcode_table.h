#ifndef OPCODE_TABLE_H
#define OPCODE_TABLE_H

/* the 3 instruction formats: R (register), I (immediate), J (jump) */
typedef enum {
    INSTR_R,
    INSTR_I,
    INSTR_J
} InstructionType;

typedef struct {
    const char *name;
    int opcode;
    int funct;   /* only used for R-type instructions, -1 otherwise */
    InstructionType type;
} OpcodeEntry;

/**
 * Looks up an instruction by its mnemonic
 * @param name the instruction name as it appeared in the source line
 * @return pointer to its table entry, or NULL if it's not a real
 *         instruction name
 */
const OpcodeEntry *opcode_lookup(const char *name);

#endif
