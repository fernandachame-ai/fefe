#ifndef SECOND_PASS_H
#define SECOND_PASS_H

#include "globals.h"
#include "symbol_table.h"
#include "memory_image.h"
#include "pending_fix.h"
#include "errors.h"

/**
 * @brief Runs the second pass of the assembler.
 *
 * Goes through every PendingFix the first pass left behind, looks up
 * the symbol it refers to, and patches the missing bits into the
 * code image:
 *   - jmp/la/call (FIX_JUMP_ADDRESS): writes the symbol's address
 *     into the instruction. If it's external we just leave it as 0,
 *     that's fine, the linker deals with it later.
 *   - branch instructions (FIX_BRANCH_IMMEDIATE): writes the distance
 *     from the branch to the target. Branch targets have to be
 *     local, so if the symbol turns out to be external that's an
 *     error.
 *   - if the symbol doesn't exist at all, that's always an error.
 *
 * @param symtab the symbol table built by the first pass
 * @param mem the code/data image built by the first pass (gets patched here)
 * @param fixes the list of things left to resolve
 * @param errors any errors found get appended here
 * @return TRUE if every fix resolved cleanly, FALSE if any errors were added
 */
Bool second_pass(Symbol *symtab, MemoryImage *mem, PendingFix *fixes, ErrorNode **errors);

#endif
