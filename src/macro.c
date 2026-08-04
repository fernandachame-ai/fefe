#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "globals.h"
#include "macro.h"
#include "filenames.h"
#include "opcode_table.h"

/* using a much bigger buffer than MAX_LINE_LENGTH as this
 * stage is not the one who is  supposed to enforce the 80-char limit
 * first_pass do that. if we used a small buffer here and a line was too long,
 *  the fgets will  cut it in  and mess with the line . */
#define LINE_BUFFER_SIZE 1024

#define MACRO_KEYWORD "mcro"
#define MACRO_END_KEYWORD "mcroend"

/* one line saved inside a macro's body */
typedef struct MacroLine {
    char *text;
    struct MacroLine *next;
} MacroLine;

/* one macro: its name + the lines that make up its body.
 * (linked list again, same reasoning as the symbol table) */
typedef struct Macro {
    char name[MAX_LABEL_LENGTH + 1];
    MacroLine *first_line;
    MacroLine *last_line;
    struct Macro *next;
} Macro;

/* string helpers */

/* fgets keeps the trailing \n if there was room for it
 * so we want to remove it if it is there*/

static void strip_newline(char *line) {
    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
    }
}

/* grabs the first word from `line` into `token`, returns a pointer to
 * whatever comes after it or NULL if the line was empty */
static const char *first_token(const char *line, char *token) {
    const char *p = line;
    int i = 0;

    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p == '\0') {
        token[0] = '\0';
        return NULL;
    }
    while (*p != '\0' && *p != ' ' && *p != '\t') {
        token[i++] = *p++;
    }
    token[i] = '\0';
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    return p;
}

/* true if there's any real text left in s besides whitespace, used to
 * catch junk left over after the macro name on a "mcro NAME" line, or
 * after "mcroend" */
static Bool has_extra_text(const char *s) {
    if (s == NULL) {
        return FALSE;
    }
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return (*s != '\0') ? TRUE : FALSE;
}

/* has to start with a letter, then letters/digits/underscores after
 * that (the booklet's own example macro is named "GEN_MAC", so unlike
 * labels, underscores are fine here) */
static Bool is_valid_macro_name(const char *name) {
    int i;
    if (name[0] == '\0' || (int)strlen(name) > MAX_LABEL_LENGTH) {
        return FALSE;
    }
    if (!isalpha((unsigned char)name[0])) {
        return FALSE;
    }
    for (i = 1; name[i] != '\0'; i++) {
        if (!isalnum((unsigned char)name[i]) && name[i] != '_') {
            return FALSE;
        }
    }
    return TRUE;
}

/* a macro can't be named after an instruction or a directive */
static Bool is_reserved_word(const char *name) {
    static const char *directive_names[] = {
        "db", "dw", "dh", "asciz", "entry", "extern", NULL
    };
    int i;

    if (opcode_lookup(name) != NULL) {
        return TRUE;
    }
    for (i = 0; directive_names[i] != NULL; i++) {
        if (strcmp(name, directive_names[i]) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

/* macro table */

/* looks up a macro by name, returns NULL if we don't know it */
static Macro *find_macro(Macro *table, const char *name) {
    Macro *cur = table;
    while (cur != NULL) {
        if (strcmp(cur->name, name) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

/* makes a new empty macro with this name, doesn't link it into the
 * table itself. the caller does that, since it already has the
 * table variable right there and it saves us a double pointer */
static Macro *add_macro(const char *name) {
    Macro *m = (Macro *)malloc(sizeof(Macro));
    if (m == NULL) {
        return NULL;
    }
    strncpy(m->name, name, MAX_LABEL_LENGTH);
    m->name[MAX_LABEL_LENGTH] = '\0';
    m->first_line = NULL;
    m->last_line = NULL;
    m->next = NULL;
    return m;
}

/* copies `text` into a new node and appends it to macro `m`'s body,
 * returns FALSE if malloc fails */
static int add_line_to_macro(Macro *m, const char *text) {
    MacroLine *node = (MacroLine *)malloc(sizeof(MacroLine));
    if (node == NULL) {
        return FALSE;
    }
    node->text = (char *)malloc(strlen(text) + 1);
    if (node->text == NULL) {
        free(node);
        return FALSE;
    }
    strcpy(node->text, text);
    node->next = NULL;

    if (m->last_line == NULL) {
        m->first_line = node;
    } else {
        m->last_line->next = node;
    }
    m->last_line = node;
    return TRUE;
}

/* frees the whole table every macro and every line inside it */
static void free_macro_table(Macro *table) {
    Macro *m = table;
    while (m != NULL) {
        Macro *next_m = m->next;
        MacroLine *l = m->first_line;
        while (l != NULL) {
            MacroLine *next_l = l->next;
            free(l->text);
            free(l);
            l = next_l;
        }
        free(m);
        m = next_m;
    }
}

/* putting it all together */

/* reads as_filename, expands every macro call into its body, and
 * writes the result out to a new .am file */
Bool expand_macros(const char *as_filename, char **am_filename_out, ErrorNode **errors) {
    FILE *in;
    FILE *out;
    char *am_filename;
    char line[LINE_BUFFER_SIZE];
    char token[LINE_BUFFER_SIZE];
    Macro *macro_table = NULL;
    Macro *current_macro = NULL;
    int in_macro_def = FALSE;
    int line_number = 0;

    /* Step 1: open the input file */
    in = fopen(as_filename, "r");
    if (in == NULL) {
        return FALSE;
    }

    /* Step 2 : figure out the .am output filename and open it */
    am_filename = replace_extension(as_filename, ".am");
    if (am_filename == NULL) {
        fclose(in);
        return FALSE;
    }

    out = fopen(am_filename, "w");
    if (out == NULL) {
        fclose(in);
        free(am_filename);
        return FALSE;
    }

    /* Step 3: go over the file line by line. each  line falls into
     * one of 3 : 1) we're inside a macro body and collecting lines,
     * 2) this line is a "mcro NAME" that starts a new macro, 3) it's a
     * normal line that might just be a call to an already defined
     * macro. */
    while (fgets(line, LINE_BUFFER_SIZE, in) != NULL) {
        const char *rest;

        line_number++;
        strip_newline(line);
        rest = first_token(line, token);

        /* case 1: we're in the middle of reading a macro's body */
        if (in_macro_def) {
            if (strcmp(token, MACRO_END_KEYWORD) == 0) {
                if (has_extra_text(rest)) {
                    error_add(errors, line_number, "extra text after 'mcroend'");
                }
                in_macro_def = FALSE;
                current_macro = NULL;
            } else if (current_macro != NULL) {
                add_line_to_macro(current_macro, line);
            }
            continue;
        }

        /* case 2: this line starts a new macro definition */
        if (strcmp(token, MACRO_KEYWORD) == 0) {
            char macro_name[LINE_BUFFER_SIZE];
            const char *after_name = first_token(rest, macro_name);

            if (!is_valid_macro_name(macro_name)) {
                error_add(errors, line_number, "'%s' is not a valid macro name", macro_name);
            } else if (is_reserved_word(macro_name)) {
                error_add(errors, line_number,
                          "'%s' is an instruction/directive name, can't be used as a macro name",
                          macro_name);
            } else if (has_extra_text(after_name)) {
                error_add(errors, line_number, "extra text after macro name '%s'", macro_name);
            } else {
                current_macro = add_macro(macro_name);
                if (current_macro != NULL) {
                    current_macro->next = macro_table;
                    macro_table = current_macro;
                }
            }
            in_macro_def = TRUE;
            continue;
        }

        /* case 3:  if it's a call to a macro we already know about it,
         * write  the macro's body instead of the line
         * itself, otherwise just copy the line */
        {
            Macro *found = (token[0] != '\0') ? find_macro(macro_table, token) : NULL;
            if (found != NULL) {
                MacroLine *l = found->first_line;
                while (l != NULL) {
                    fprintf(out, "%s\n", l->text);
                    l = l->next;
                }
            } else {
                fprintf(out, "%s\n", line);
            }
        }
    }

    /* Step 4: clean up and hand back the .am filename */
    fclose(in);
    fclose(out);
    free_macro_table(macro_table);

    *am_filename_out = am_filename;
    return error_list_has_errors(*errors) ? FALSE : TRUE;
}
