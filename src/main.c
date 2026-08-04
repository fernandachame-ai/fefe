#include <stdio.h>
#include <stdlib.h>

#include "globals.h"
#include "macro.h"
#include "symbol_table.h"
#include "memory_image.h"
#include "pending_fix.h"
#include "errors.h"
#include "first_pass.h"
#include "second_pass.h"
#include "output.h"

/* This runs one file through the whole assembler: macros -> first pass ->
 * second pass -> write the output files and  returns FALSE if anything
 * failed */
static Bool assemble_file(const char *as_filename) {
    char *am_filename = NULL;
    Symbol *symtab = NULL;
    MemoryImage mem;
    PendingFix *fixes = NULL;
    ErrorNode *errors = NULL;
    Bool success;

    /* Step 1: pre-assembler, it expands macros -> produces the .am file after.
     * if it finds a bad macro name or extra text on a mcro/mcroend line it
     * reports that here, everything else about a macro's body gets caught
     * later once it's expanded into the .am file */
    if (!expand_macros(as_filename, &am_filename, &errors)) {
        if (error_list_has_errors(errors)) {
            error_print_all(errors, as_filename);
        } else {
            fprintf(stderr, "%s: could not read/expand macros\n", as_filename);
        }
        error_list_free(errors);
        return FALSE;
    }

    /* Step 2: first pass, reads the .am file and builds the symbol
     * table + memory image + list of pending fixes. if it fails it
     * prints all the errors and stop  */
    if (!first_pass(am_filename, &symtab, &mem, &fixes, &errors)) {
        error_print_all(errors, am_filename);
        printf("%s: first pass failed, skipping output files\n", as_filename);
        success = FALSE;
    }
    /* Step 3: second pass, resolves every pending fix
     * like labels that the address is not addressed yet .
     * if it fails, print the errors and stop here */
    else if (!second_pass(symtab, &mem, fixes, &errors)) {
        error_print_all(errors, am_filename);
        printf("%s: second pass failed, skipping output files\n", as_filename);
        success = FALSE;
    }
    /* Step 4: write the .ob/.ent/.ext files. if this fails it's not a src code
     * problem, more likely something like a permissions error while
     * creating the file */
    else if (!write_output_files(as_filename, symtab, &mem, fixes)) {
        printf("%s: could not write output files\n", as_filename);
        success = FALSE;
    } else {
        printf("%s: assembled successfully\n", as_filename);
        success = TRUE;
    }

    error_list_free(errors);
    pending_fix_free(fixes);
    symbol_table_free(symtab);
    free(am_filename);
    return success;
}

int main(int argc, char *argv[]) {
    int i;
    Bool all_ok = TRUE;

    if (argc < 2) {
        fprintf(stderr, "usage: %s file1.as [file2.as ...]\n", argv[0]);
        return 1;
    }

    /* if one file has errors we still keep going and try the other files,
     * but we remember the failed file in order to return an appropriate
     *  exit code at the end not 0*/
    for (i = 1; i < argc; i++) {
        if (!assemble_file(argv[i])) {
            all_ok = FALSE;
        }
    }

    return all_ok ? 0 : 1;
}
