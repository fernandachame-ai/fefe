#ifndef MACRO_H
#define MACRO_H

#include "globals.h"
#include "errors.h"

/**
 * @brief Runs the pre-assembler (macro expansion) stage.
 * Scans as_filename for macro definitions example :
 *     mcro NAME
 *     ... lines ...
 *     mcroend
 *
 * and every later line that's just a macro name gets replaced with
 * those captured lines. The mcro/mcroend lines are removed
 * from the output.
 * This stage checks the two things it's actually responsible for:
 * that the macro's name is legal, and that there's no extra text on
 * the mcro/mcroend lines themselves. anything wrong inside a macro's
 * body still gets caught later, once it's expanded.
 *
 * @param as_filename the input file, should end with ".as"
 * @param am_filename_out on success, set to a malloc'd string holding
 * the name of the expanded output file usinf the same name with ".am"
 * instead of ".as" so caller has to free() it.
 * @param errors any macro-name/syntax errors found get appended here
 * @return TRUE on success or FALSE if the input file couldn't be
 * opened, the output file couldn't be created, or a macro error was found
 */
Bool expand_macros(const char *as_filename, char **am_filename_out, ErrorNode **errors);

#endif
