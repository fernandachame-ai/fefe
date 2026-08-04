#include <stdlib.h>
#include <string.h>

#include "pending_fix.h"

PendingFix *pending_fix_add(PendingFix **list, int code_offset, const char *symbol_name,
                             FixType type, int line_number) {
    PendingFix *fix = (PendingFix *)malloc(sizeof(PendingFix));
    if (fix == NULL) {
        return NULL;
    }
    fix->code_offset = code_offset;
    strncpy(fix->symbol_name, symbol_name, MAX_LABEL_LENGTH);
    fix->symbol_name[MAX_LABEL_LENGTH] = '\0';
    fix->type = type;
    fix->line_number = line_number;

    /* insert at the tail, so entries end up in the same order the
     * instructions appeared in the source. makes the .ext file
     * output easier to read while debugging */
    fix->next = NULL;
    if (*list == NULL) {
        *list = fix;
    } else {
        PendingFix *cur = *list;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = fix;
    }
    return fix;
}

void pending_fix_free(PendingFix *list) {
    PendingFix *cur = list;
    while (cur != NULL) {
        PendingFix *next = cur->next;
        free(cur);
        cur = next;
    }
}
