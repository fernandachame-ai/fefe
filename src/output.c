#include <stdio.h>
#include <stdlib.h>

#include "output.h"
#include "filenames.h"

static Bool write_object_file(const char *as_filename, MemoryImage *mem) {
    char *ob_filename = replace_extension(as_filename, ".ob");
    FILE *out;
    unsigned char combined[MAX_CODE_BYTES + MAX_DATA_BYTES];
    int total_length;
    int address;
    int i;

    if (ob_filename == NULL) {
        return FALSE;
    }
    out = fopen(ob_filename, "w");
    if (out == NULL) {
        free(ob_filename);
        return FALSE;
    }

    /* the .ob file wants the code image and the data image one after
     * the other, as if they were one big block of memory  so we
     * copy both into a single array before writing anything out */
    for (i = 0; i < mem->code_length; i++) {
        combined[i] = mem->code[i];
    }
    for (i = 0; i < mem->data_length; i++) {
        combined[mem->code_length + i] = mem->data[i];
    }
    total_length = mem->code_length + mem->data_length;

    /* header line: code size, then data size */
    fprintf(out, "%d %d\n", mem->code_length, mem->data_length);

    /* now the actual bytes, 4 per row: address followed by each byte
     * in hex. the last row can have fewer than 4 bytes if the total
     * isn't a multiple of 4. */
    address = IC_INIT_ADDRESS;
    i = 0;
    while (i < total_length) {
        int bytes_in_row = (total_length - i < 4) ? (total_length - i) : 4;
        int b;
        fprintf(out, "%04d", address);
        for (b = 0; b < bytes_in_row; b++) {
            fprintf(out, " %02X", combined[i + b]);
        }
        fprintf(out, "\n");
        i += bytes_in_row;
        address += bytes_in_row;
    }

    fclose(out);
    free(ob_filename);
    return TRUE;
}

static Bool write_entries_file(const char *as_filename, Symbol *symtab) {
    Symbol *sym;
    Bool any_entries = FALSE;
    char *ent_filename;
    FILE *out;

    for (sym = symtab; sym != NULL; sym = sym->next) {
        if (sym->is_entry) {
            any_entries = TRUE;
            break;
        }
    }
    if (!any_entries) {
        return TRUE; /* no entries, no file needed , not an error */
    }

    ent_filename = replace_extension(as_filename, ".ent");
    if (ent_filename == NULL) {
        return FALSE;
    }
    out = fopen(ent_filename, "w");
    if (out == NULL) {
        free(ent_filename);
        return FALSE;
    }

    for (sym = symtab; sym != NULL; sym = sym->next) {
        if (sym->is_entry) {
            fprintf(out, "%s %04d\n", sym->name, sym->address);
        }
    }

    fclose(out);
    free(ent_filename);
    return TRUE;
}

static Bool write_externals_file(const char *as_filename, Symbol *symtab, PendingFix *fixes) {
    PendingFix *fix;
    Bool any_externals = FALSE;
    char *ext_filename;
    FILE *out;

    for (fix = fixes; fix != NULL; fix = fix->next) {
        Symbol *sym = symbol_table_find(symtab, fix->symbol_name);
        if (sym != NULL && sym->kind == SYMBOL_EXTERNAL) {
            any_externals = TRUE;
            break;
        }
    }
    if (!any_externals) {
        return TRUE;
    }

    ext_filename = replace_extension(as_filename, ".ext");
    if (ext_filename == NULL) {
        return FALSE;
    }
    out = fopen(ext_filename, "w");
    if (out == NULL) {
        free(ext_filename);
        return FALSE;
    }

    for (fix = fixes; fix != NULL; fix = fix->next) {
        Symbol *sym = symbol_table_find(symtab, fix->symbol_name);
        if (sym != NULL && sym->kind == SYMBOL_EXTERNAL) {
            fprintf(out, "%s %04d\n", sym->name, IC_INIT_ADDRESS + fix->code_offset);
        }
    }

    fclose(out);
    free(ext_filename);
    return TRUE;
}

Bool write_output_files(const char *as_filename, Symbol *symtab, MemoryImage *mem, PendingFix *fixes) {
    Bool ok = TRUE;
    if (!write_object_file(as_filename, mem)) {
        ok = FALSE;
    }
    if (!write_entries_file(as_filename, symtab)) {
        ok = FALSE;
    }
    if (!write_externals_file(as_filename, symtab, fixes)) {
        ok = FALSE;
    }
    return ok;
}
