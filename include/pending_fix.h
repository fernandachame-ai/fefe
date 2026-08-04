#ifndef PENDING_FIX_H
#define PENDING_FIX_H

#include "globals.h"

/*
 * When the first pass hits an instruction whose operand is a label,
 * it usually can't finish encoding it yet. the label might be
 * defined further down the file, or be external and only resolved
 * at link time. So instead it leaves those bits as 0 and adds one of
 * these to a list, so the second pass knows what still needs fixing.
 */
typedef enum {
    FIX_BRANCH_IMMEDIATE, /* bne/beq/blt/bgt, 16-bit relative distance */
    FIX_JUMP_ADDRESS      /* jmp/la/call, 25-bit absolute address */
} FixType;

typedef struct PendingFix {
    int code_offset;   /* where in the code image the word starts */
    char symbol_name[MAX_LABEL_LENGTH + 1];
    FixType type;
    int line_number;   /* so we can print a useful error later */
    struct PendingFix *next;
} PendingFix;

/**
 * Adds a new pending fix to the end of the list.
 * @param list pointer to the list head
 * @param code_offset byte offset in the code image where the fix goes
 * @param symbol_name the label that still needs to be resolved
 * @param type FIX_BRANCH_IMMEDIATE or FIX_JUMP_ADDRESS
 * @param line_number source line, used for error messages later
 * @return pointer to the new node, or NULL if malloc failed
 */
PendingFix *pending_fix_add(PendingFix **list, int code_offset, const char *symbol_name,
                             FixType type, int line_number);

void pending_fix_free(PendingFix *list);

#endif
