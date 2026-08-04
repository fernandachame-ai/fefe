#ifndef FIRST_PASS_H
#define FIRST_PASS_H

#include "globals.h"
#include "symbol_table.h"
#include "memory_image.h"
#include "pending_fix.h"
#include "errors.h"

/*
 * this  builds the symbol table and the code/data image, checks operand
 * counts and types, catches duplicate/reserved labels, validates the
 * .db/.dw/.dh comma syntax and value ranges, etc */

/**
 * @brief Runs the first pass of the assembler.
 *
 * Reads the .am file (source after macros were already expanded) line
 * by line and, for each line:
 *   - registers any label it defines in the symbol table
 *   - encodes instructions into the code image as far as it can
 *   - encodes .db/.dw/.dh/.asciz directives into the data image
 *   - for any operand that's a label whose address we don't know yet,
 *     leaves that part of the word as 0 and adds a PendingFix so the
 *     second pass can come back and fill it in later
 *
 * @param am_filename the macro-expanded source file to read
 * @param symtab gets filled in with every symbol found
 * @param mem gets filled in with the code + data image
 * @param fixes gets filled in with the list of things still left to patch
 * @param errors any errors found get appended here
 * @return TRUE if no errors were found (only then does it make sense
 *         to go on to the second pass), FALSE otherwise
 */
Bool first_pass(const char *am_filename, Symbol **symtab, MemoryImage *mem,
                 PendingFix **fixes, ErrorNode **errors);

#endif
