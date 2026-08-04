#ifndef FILENAMES_H
#define FILENAMES_H

/* Swaps the ".as" ending of a filename for something else.
 * example  replace_extension("prog.as", ".ob") returns "prog.ob"
 * Returned string is malloc'd, caller has to free() it. */
char *replace_extension(const char *filename, const char *new_ext);

#endif
