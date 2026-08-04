#include <stddef.h>

#include "second_pass.h"

Bool second_pass(Symbol *symtab, MemoryImage *mem, PendingFix *fixes, ErrorNode **errors) {
    PendingFix *fix;

    /* go over every fix the first pass left us one at a time */
    for (fix = fixes; fix != NULL; fix = fix->next) {
        Symbol *sym = symbol_table_find(symtab, fix->symbol_name);

        /* symbol was never defined anywhere, local or extern - error */
        if (sym == NULL) {
            error_add(errors, fix->line_number, "undefined symbol '%s'", fix->symbol_name);
            continue;
        }

        if (fix->type == FIX_BRANCH_IMMEDIATE) {
            long instruction_address;
            long distance;

            /* branch targets can't be external, only jmp/la/call can */
            if (sym->kind == SYMBOL_EXTERNAL) {
                error_add(errors, fix->line_number,
                          "'%s' is external, but branch targets must be local", fix->symbol_name);
                continue;
            }

            /* the immediate field holds the distance from this
             * instruction to the target, not the target's raw address */
            instruction_address = IC_INIT_ADDRESS + fix->code_offset;
            distance = sym->address - instruction_address;
            memory_image_patch_immediate(mem, fix->code_offset, distance);
        } else { /* FIX_JUMP_ADDRESS, used by jmp/la/call */
            long address = (sym->kind == SYMBOL_EXTERNAL) ? 0 : sym->address;
            memory_image_patch_address(mem, fix->code_offset, address);
        }
    }

    return error_list_has_errors(*errors) ? FALSE : TRUE;
}
