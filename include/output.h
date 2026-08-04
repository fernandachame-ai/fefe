#ifndef OUTPUT_H
#define OUTPUT_H

#include "globals.h"
#include "symbol_table.h"
#include "memory_image.h"
#include "pending_fix.h"

/**
 * @brief Writes the assembler's output files.
 *
 * The output files are named after as_filename (so "prog.as" gives
 * "prog.ob", and "prog.ent"/"prog.ext" if needed):
 *   - .ob  : always written. First line is "<code size> <data size>",
 *     then the code+data image, 4 bytes per line as address + hex.
 *   - .ent : only written if there's at least one .entry symbol.
 *   - .ext : only written if an external symbol actually got used
 *     somewhere (used twice = two lines in the file).
 *
 * @param as_filename original input filename, used to derive the output names
 * @param symtab the final symbol table
 * @param mem the final code/data image
 * @param fixes used to find which external symbols were actually used
 * @return TRUE on success, FALSE if a file couldn't be created
 */
Bool write_output_files(const char *as_filename, Symbol *symtab, MemoryImage *mem, PendingFix *fixes);

#endif
