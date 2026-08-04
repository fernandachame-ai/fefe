#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "globals.h"

/* what kind of symbol this is (where it was defined). a symbol can
 * ALSO separately be marked as an entry, see is_entry below that's
 * not part of this enum since it's an independent flag */
typedef enum {
    SYMBOL_CODE,
    SYMBOL_DATA,
    SYMBOL_EXTERNAL
} SymbolKind;

/* Represents one symbol (label) found in the source file, and its
 * place in the symbol table.
 *
 * The symbol table itself is just a linked list of these Symbol
 * structs. We used a linked list instead of an array here because we
 * don't know in advance how many labels a program will define, and
 * the memory image is the only part of this project that's allowed
 * to be a fixed size array. */
typedef struct Symbol {
    char name[MAX_LABEL_LENGTH + 1];
    int address;
    SymbolKind kind;
    Bool is_entry;
    struct Symbol *next;
} Symbol;

/**
 * Looks up a symbol by name in the table.
 * @param table the symbol table (linked list head)
 * @param name the symbol name to search for
 * @return pointer to the matching Symbol, or NULL if not found
 */
Symbol *symbol_table_find(Symbol *table, const char *name);

/**
 * Adds a new symbol to the front of the table.
 * This function does NOT check for duplicate names  the caller is
 * expected to call symbol_table_find first and print an error of
 * their own if the symbol already exists.
 * @param table pointer to the symbol table head
 * @param name the symbol's name
 * @param address the symbol's address / value
 * @param kind whether it's a code, data, or external symbol
 * @return pointer to the newly added Symbol, or NULL if malloc failed
 */
Symbol *symbol_table_add(Symbol **table, const char *name, int address, SymbolKind kind);

/**
 * Marks an existing symbol as a ".entry" symbol.
 * @param table the symbol table
 * @param name the symbol to mark
 * @return TRUE if the symbol was found and marked, FALSE if there's
 *         no symbol with that name in the table
 */
Bool symbol_table_mark_entry(Symbol *table, const char *name);

/**
 * Shifts every "data" symbol's address by shift_amount.
 * This has to run once, after the first pass finishes reading the
 * whole file and we finally know how big the code image ended up
 * being  data symbols were stored as simple offsets counting from 0
 * up to that point, and now need the code size added on top so their
 * addresses line up with where the data image actually sits in
 * memory (right after the code image).
 * @param table the symbol table
 * @param shift_amount how much to add to each data symbol's address
 */
void symbol_table_shift_data_symbols(Symbol *table, int shift_amount);

/* frees the whole linked list */
void symbol_table_free(Symbol *table);

#endif
