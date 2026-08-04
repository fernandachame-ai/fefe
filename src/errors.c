#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include "errors.h"

/* buffer for building one error message. */
#define ERROR_MESSAGE_BUFFER_SIZE 256

/* builds one error message  and appends a new node withit to the end of the list,
 * so errors come out in the order they were found */
void error_add(ErrorNode **list, int line_number, const char *format, ...) {
    ErrorNode *node;
    char buffer[ERROR_MESSAGE_BUFFER_SIZE];
    va_list args;

    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);

    node = (ErrorNode *)malloc(sizeof(ErrorNode));
    if (node == NULL) {
        return; /* malloc failed, not much we can do about that here */
    }
    node->line_number = line_number;
    node->message = (char *)malloc(strlen(buffer) + 1);
    if (node->message == NULL) {
        free(node);
        return;
    }
    strcpy(node->message, buffer);
    node->next = NULL;

    if (*list == NULL) {
        *list = node;
    } else {
        ErrorNode *cur = *list;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = node;
    }
}

/* an empty list means no errors were found, this is what the
 * pass functions check to decide whether to keep going or bail */
Bool error_list_has_errors(ErrorNode *list) {
    return (list != NULL) ? TRUE : FALSE;
}

/* prints every error in the list to stderr, one per line, with the
 * filename and line number stuck on the front of each one */
void error_print_all(ErrorNode *list, const char *filename) {
    ErrorNode *cur = list;
    while (cur != NULL) {
        fprintf(stderr, "%s:%d: %s\n", filename, cur->line_number, cur->message);
        cur = cur->next;
    }
}

/* frees the whole list, including each node's message string */
void error_list_free(ErrorNode *list) {
    ErrorNode *cur = list;
    while (cur != NULL) {
        ErrorNode *next = cur->next;
        free(cur->message);
        free(cur);
        cur = next;
    }
}
