#include <stdlib.h>
#include <string.h>

#include "symbol_table.h"

Symbol *symbol_table_find(Symbol *table, const char *name) {
    Symbol *cur = table;
    while (cur != NULL) {
        if (strcmp(cur->name, name) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

Symbol *symbol_table_add(Symbol **table, const char *name, int address, SymbolKind kind) {
    Symbol *sym = (Symbol *)malloc(sizeof(Symbol));
    if (sym == NULL) {
        return NULL;
    }
    strncpy(sym->name, name, MAX_LABEL_LENGTH);
    sym->name[MAX_LABEL_LENGTH] = '\0';
    sym->address = address;
    sym->kind = kind;
    sym->is_entry = FALSE;
    sym->next = *table;
    *table = sym;
    return sym;
}

Bool symbol_table_mark_entry(Symbol *table, const char *name) {
    Symbol *sym = symbol_table_find(table, name);
    if (sym == NULL) {
        return FALSE;
    }
    sym->is_entry = TRUE;
    return TRUE;
}

void symbol_table_shift_data_symbols(Symbol *table, int shift_amount) {
    Symbol *cur = table;
    while (cur != NULL) {
        if (cur->kind == SYMBOL_DATA) {
            cur->address += shift_amount;
        }
        cur = cur->next;
    }
}

void symbol_table_free(Symbol *table) {
    Symbol *cur = table;
    while (cur != NULL) {
        Symbol *next = cur->next;
        free(cur);
        cur = next;
    }
}
