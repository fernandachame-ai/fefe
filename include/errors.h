#ifndef ERRORS_H
#define ERRORS_H

#include "globals.h"

/*
 * List of error messages that are collect while assembling.
 * In order to have all the problems we don't stop at the first error
 * we collect all of them and print it all at the end,
 * and just skip making output files if anything went wrong.
 */
typedef struct ErrorNode {
    int line_number;
    char *message;
    struct ErrorNode *next;
} ErrorNode;

/**
 * Adds one error message to the end of the list. Works like printf
 * pass a format string and the arguments to fill it in.
 * @param list pointer to the error list head
 * @param line_number the source line the error happened on (0 if n/a)
 * @param format printf-style format string for the message
 */
void error_add(ErrorNode **list, int line_number, const char *format, ...);

Bool error_list_has_errors(ErrorNode *list);

/* prints every error in the list to stderr, one per line, in the
 * form "filename:line: message" */
void error_print_all(ErrorNode *list, const char *filename);

void error_list_free(ErrorNode *list);

#endif
