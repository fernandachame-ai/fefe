#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "first_pass.h"
#include "opcode_table.h"

#define LINE_BUFFER_SIZE 1024 /* big buffer, we check the real 80-char limit ourselves below */

/* none of the  instructions  take more than 3 operands,
 * but inorder to rise errors when there are too many we keep the number big
 * so we can identify and instead of dropping te extra operands
 * and giving an incorrect answer */
#define MAX_OPERANDS 6

/* .entry can point at a label that shows up later in the file, so we
 * can't just mark it right away  we save the request here and go
 * back and resolve all of them after we've read the whole file. */
typedef struct PendingEntry {
    char name[MAX_LABEL_LENGTH + 1];
    int line_number;
    struct PendingEntry *next;
} PendingEntry;

/* makes a new pending-entry node and sticks it on the front of the list */
static void pending_entry_add(PendingEntry **list, const char *name, int line_number) {
    PendingEntry *node = (PendingEntry *)malloc(sizeof(PendingEntry));
    if (node == NULL) {
        return;
    }
    strncpy(node->name, name, MAX_LABEL_LENGTH);
    node->name[MAX_LABEL_LENGTH] = '\0';
    node->line_number = line_number;
    node->next = *list;
    *list = node;
}

/* frees every node in the list */
static void pending_entry_free(PendingEntry *list) {
    while (list != NULL) {
        PendingEntry *next = list->next;
        free(list);
        list = next;
    }
}

/* string helpers */

/* fgets keeps the newline character if it fit, get rid of it so we
 * don't have to think about it for the rest of the line's life */
static void strip_newline(char *line) {
    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
    }
}

/* walks p forward past spaces/tabs, stops at the first real character
 * (or the end of the string) */
static const char *skip_whitespace(const char *p) {
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    return p;
}

/* true if there's any real text left in s besides whitespace  used
 * to catch junk trailing after an operand that should've been the
 * last thing on the line */

static Bool has_extra_text(const char *s) {
    return (*skip_whitespace(s) != '\0') ? TRUE : FALSE;
}

/* grabs the next word out of s into token, returns a pointer to
 * whatever comes right after it */
static const char *first_token(const char *s, char *token) {
    const char *p = skip_whitespace(s);
    int i = 0;
    if (*p == '\0') {
        token[0] = '\0';
        return p;
    }
    while (*p != '\0' && *p != ' ' && *p != '\t') {
        token[i++] = *p++;
    }
    token[i] = '\0';
    return skip_whitespace(p);
}

/* checks if the line starts with a label like "NAME:"  if so,
 * copies the name out and returns a pointer past the colon */
static const char *try_parse_label(const char *line, char *label_out) {
    const char *p = line;
    int i = 0;
    if (*p == '\0' || *p == ' ' || *p == '\t') {
        return NULL;
    }
    while (*p != '\0' && *p != ':' && *p != ' ' && *p != '\t') {
        if (i < MAX_LABEL_LENGTH) {
            label_out[i++] = *p;
        }
        p++;
    }
    if (*p != ':') {
        return NULL;
    }
    label_out[i] = '\0';
    return p + 1;
}

/* checks the syntax rules for a label: has to start with a letter,
 * then only letters/digits after that, and 31 chars max */
static Bool is_valid_label_name(const char *name) {
    int i;
    if (name[0] == '\0' || (int)strlen(name) > MAX_LABEL_LENGTH) {
        return FALSE;
    }
    if (!isalpha((unsigned char)name[0])) {
        return FALSE;
    }
    for (i = 1; name[i] != '\0'; i++) {
        if (!isalnum((unsigned char)name[i])) {
            return FALSE;
        }
    }
    return TRUE;
}

/*the label cnat be named after an instruction or a
 *directive so we need to check if the name is legal */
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

/* parses something like "$7" into the register number 7, fails on
 * anything that isn't $ followed by a number from 0 to 31 */
static Bool parse_register(const char *tok, int *reg_out) {
    char *endptr;
    long val;
    if (tok[0] != '$') {
        return FALSE;
    }
    val = strtol(tok + 1, &endptr, 10);
    if (*endptr != '\0' || endptr == tok + 1) {
        return FALSE;
    }
    if (val < 0 || val >= NUM_REGISTERS) {
        return FALSE;
    }
    *reg_out = (int)val;
    return TRUE;
}

/* parses a plain integer, optional +/- sign then digits, fails if
 * there's any leftover junk after the number */
static Bool parse_number(const char *tok, long *val_out) {
    char *endptr;
    if (tok[0] == '\0') {
        return FALSE;
    }
    *val_out = strtol(tok, &endptr, 10);
    return (*endptr == '\0') ? TRUE : FALSE;
}

/* splits on commas, trims spaces around each piece. returns how many
 * operands it found (up to max_operands) */
static int split_operands(const char *s, char operands[][MAX_LINE_LENGTH + 1], int max_operands) {
    int count = 0;
    const char *p = s;
    while (*p != '\0' && count < max_operands) {
        const char *start;
        int len;
        p = skip_whitespace(p);
        start = p;
        while (*p != '\0' && *p != ',') {
            p++;
        }
        len = (int)(p - start);
        while (len > 0 && (start[len - 1] == ' ' || start[len - 1] == '\t')) {
            len--;
        }
        if (len > MAX_LINE_LENGTH) {
            len = MAX_LINE_LENGTH;
        }
        strncpy(operands[count], start, len);
        operands[count][len] = '\0';
        count++;
        if (*p == ',') {
            p++;
        }
    }
    return count;
}

/* pack the fields of an instruction into one 32-bit word */

/* R-type: opcode + rs + rt + rd + funct */
static unsigned long encode_r_type(int opcode, int rs, int rt, int rd, int funct) {
    unsigned long word = 0;
    word = word | ((unsigned long)opcode << 26);
    word = word | ((unsigned long)(rs & 0x1F) << 21);
    word = word | ((unsigned long)(rt & 0x1F) << 16);
    word = word | ((unsigned long)(rd & 0x1F) << 11);
    word = word | ((unsigned long)(funct & 0x1F) << 6);
    return word;
}

/* I-type: opcode + rs + rt + a 16-bit immediate value */
static unsigned long encode_i_type(int opcode, int rs, int rt, long immed) {
    unsigned long word = 0;
    word = word | ((unsigned long)opcode << 26);
    word = word | ((unsigned long)(rs & 0x1F) << 21);
    word = word | ((unsigned long)(rt & 0x1F) << 16);
    word = word | ((unsigned long)immed & 0xFFFF);
    return word;
}

/* J-type: opcode + a "is this a register operand" bit + a 25-bit address */
static unsigned long encode_j_type(int opcode, int reg_bit, long address) {
    unsigned long word = 0;
    word = word | ((unsigned long)opcode << 26);
    word = word | ((unsigned long)(reg_bit & 0x1) << 25);
    word = word | ((unsigned long)address & 0x1FFFFFF);
    return word;
}

/* .db / .dw / .dh / .asciz */

/* .db/.dw/.dh take a comma-separated list of numbers
 * comma rules : exactly one comma between two numbers, any amount
 * of spaces or tabs around are fine, no comma before the first number
 * and no comma  after the last one  */
static void handle_number_list_directive(const char *rest, int bytes_per_value, MemoryImage *mem,
                                          int line_number, ErrorNode **errors) {
    const char *p = skip_whitespace(rest);
    long range_min, range_max;

    /* each value has to fit in the byte width of this directive 
     * using the signed two complement range for that width */
    if (bytes_per_value == 1) {
        range_min = -128L;
        range_max = 127L;
    } else if (bytes_per_value == 2) {
        range_min = -32768L;
        range_max = 32767L;
    } else {
        range_min = -2147483647L - 1;
        range_max = 2147483647L;
    }

    if (*p == '\0') {
        error_add(errors, line_number, "directive needs at least one number");
        return;
    }

    while (TRUE) {
        char token[MAX_LINE_LENGTH + 1];
        const char *start;
        int len;
        long value;

        if (*p == ',') {
            error_add(errors, line_number, "unexpected ',', a number was expected there");
            return;
        }

        start = p;
        while (*p != '\0' && *p != ',' && *p != ' ' && *p != '\t') {
            p++;
        }
        len = (int)(p - start);
        if (len == 0 || len > MAX_LINE_LENGTH) {
            error_add(errors, line_number, "expected a number");
            return;
        }
        strncpy(token, start, len);
        token[len] = '\0';

        if (!parse_number(token, &value)) {
            error_add(errors, line_number, "'%s' is not a valid number", token);
        } else if (value < range_min || value > range_max) {
            error_add(errors, line_number, "%ld is too big/small for this directive", value);
        } else {
            int b;
            for (b = 0; b < bytes_per_value; b++) {
                unsigned char byte = (unsigned char)((value >> (8 * b)) & 0xFF);
                if (!memory_image_add_data_byte(mem, byte)) {
                    error_add(errors, line_number, "data image is full (MAX_DATA_BYTES exceeded)");
                    return;
                }
            }
        }

        p = skip_whitespace(p);
        if (*p == '\0') {
            return; /* last value, no trailing comma  all good */
        }
        if (*p != ',') {
            error_add(errors, line_number, "expected ',' between numbers");
            return;
        }
        p = skip_whitespace(p + 1);
        if (*p == '\0') {
            error_add(errors, line_number, "trailing ',' with nothing after it");
            return;
        }
    }
}

/* reads the quoted string after .asciz and copies each character
 * into the data image one byte at a time, then tacks on a final \0
 * so it's a proper c string when it's loaded at runtime */
static void handle_asciz_directive(const char *rest, MemoryImage *mem, int line_number, ErrorNode **errors) {
    const char *p = skip_whitespace(rest);
    if (*p != '"') {
        error_add(errors, line_number, "expected a quoted string after .asciz");
        return;
    }
    p++;
    while (*p != '\0' && *p != '"') {
        /* only printable ascii is allowed inside the string */
        if (!isprint((unsigned char)*p)) {
            error_add(errors, line_number, "string has a non-printable character in it");
            return;
        }
        memory_image_add_data_byte(mem, (unsigned char)*p);
        p++;
    }
    if (*p != '"') {
        error_add(errors, line_number, "unterminated string in .asciz");
        return;
    }
    memory_image_add_data_byte(mem, '\0');
}

/* one function per instruction "shape" */

/* add/sub/and/or/nor, all of them take 3 registers, $rs,$rt,$rd */
static void handle_r_arith(const OpcodeEntry *entry, const char *rest, MemoryImage *mem,
                            int line_number, ErrorNode **errors) {
    char operands[MAX_OPERANDS][MAX_LINE_LENGTH + 1];
    int rs, rt, rd, offset;
    if (split_operands(rest, operands, MAX_OPERANDS) != 3
        || !parse_register(operands[0], &rs) || !parse_register(operands[1], &rt)
        || !parse_register(operands[2], &rd)) {
        error_add(errors, line_number, "'%s' expects 3 register operands ($rs,$rt,$rd)", entry->name);
        return;
    }
    memory_image_add_code_word(mem, encode_r_type(entry->opcode, rs, rt, rd, entry->funct), &offset);
}

/* move / mvhi / mvlo are written as "op $dest,$src", but weirdly the
 * encoding puts the DESTINATION register in the "rs" slot and the
 * SOURCE register in the "rd" slot, backwards from what you'd guess.
 * I only found this by decoding a worked example ("move $20,$4")
 * byte by byte, so trust this over intuition here. */
static void handle_r_move(const OpcodeEntry *entry, const char *rest, MemoryImage *mem,
                           int line_number, ErrorNode **errors) {
    char operands[MAX_OPERANDS][MAX_LINE_LENGTH + 1];
    int dest, src, offset;
    if (split_operands(rest, operands, MAX_OPERANDS) != 2
        || !parse_register(operands[0], &dest) || !parse_register(operands[1], &src)) {
        error_add(errors, line_number, "'%s' expects 2 register operands ($dest,$src)", entry->name);
        return;
    }
    memory_image_add_code_word(mem, encode_r_type(entry->opcode, dest, 0, src, entry->funct), &offset);
}

/* addi/subi/andi/ori/nori/lb/sb/lw/sw/lh/sh, all written as
 * "$rs,immed,$rt", the immediate can be negative */
static void handle_i_arith(const OpcodeEntry *entry, const char *rest, MemoryImage *mem,
                            int line_number, ErrorNode **errors) {
    char operands[MAX_OPERANDS][MAX_LINE_LENGTH + 1];
    int rs, rt, offset;
    long immed;
    if (split_operands(rest, operands, MAX_OPERANDS) != 3
        || !parse_register(operands[0], &rs) || !parse_number(operands[1], &immed)
        || !parse_register(operands[2], &rt)) {
        error_add(errors, line_number, "'%s' expects '$rs,immed,$rt'", entry->name);
        return;
    }
    memory_image_add_code_word(mem, encode_i_type(entry->opcode, rs, rt, immed), &offset);
}

/* bne/beq/blt/bgt, written as "$rs,$rt,label". we don't know the label's
 * address yet so we just leave the immediate as 0 for now and let
 * the second pass fill in the real distance once it knows */
static void handle_i_branch(const OpcodeEntry *entry, const char *rest, MemoryImage *mem,
                             PendingFix **fixes, int line_number, ErrorNode **errors) {
    char operands[MAX_OPERANDS][MAX_LINE_LENGTH + 1];
    int rs, rt, offset;
    if (split_operands(rest, operands, MAX_OPERANDS) != 3
        || !parse_register(operands[0], &rs) || !parse_register(operands[1], &rt)
        || !is_valid_label_name(operands[2])) {
        error_add(errors, line_number, "'%s' expects '$rs,$rt,label'", entry->name);
        return;
    }
    memory_image_add_code_word(mem, encode_i_type(entry->opcode, rs, rt, 0), &offset);
    pending_fix_add(fixes, offset, operands[2], FIX_BRANCH_IMMEDIATE, line_number);
}

/* jmp/la/call, just one operand, a label. jmp also lets you give it
 * a register instead ("jmp $5"), the other two don't */
static void handle_j_target(const OpcodeEntry *entry, const char *rest, MemoryImage *mem,
                             PendingFix **fixes, int line_number, ErrorNode **errors,
                             Bool allow_register_form) {
    char token[MAX_LINE_LENGTH + 1];
    const char *after;
    int offset;
    after = first_token(rest, token);
    if (token[0] == '\0') {
        error_add(errors, line_number, "'%s' expects an operand", entry->name);
        return;
    }
    if (has_extra_text(after)) {
        error_add(errors, line_number, "'%s' takes only one operand", entry->name);
        return;
    }
    if (allow_register_form && token[0] == '$') {
        int reg;
        if (!parse_register(token, &reg)) {
            error_add(errors, line_number, "'%s' has an invalid register operand", entry->name);
            return;
        }
        memory_image_add_code_word(mem, encode_j_type(entry->opcode, 1, reg), &offset);
        return;
    }
    if (!is_valid_label_name(token)) {
        error_add(errors, line_number, "'%s' has an invalid label operand '%s'", entry->name, token);
        return;
    }
    memory_image_add_code_word(mem, encode_j_type(entry->opcode, 0, 0), &offset);
    pending_fix_add(fixes, offset, token, FIX_JUMP_ADDRESS, line_number);
}

/* runs the whole first pass */

/* reads the .am file top to bottom, one line at a time, and for each
 * line builds up the symbol table plus the code/data image. anything
 * that depends on a label we haven't seen the address of yet gets
 * left as 0 and added to the fixes list for the second pass to
 * finish off later. full doc comment is in the header file. */
Bool first_pass(const char *am_filename, Symbol **symtab, MemoryImage *mem,
                 PendingFix **fixes, ErrorNode **errors) {
    FILE *in;
    char raw_line[LINE_BUFFER_SIZE];
    int line_number = 0;
    PendingEntry *pending_entries = NULL;

    /* Step 1: open the .am file (already macro-expanded by this point) */
    in = fopen(am_filename, "r");
    if (in == NULL) {
        error_add(errors, 0, "could not open '%s'", am_filename);
        return FALSE;
    }

    memory_image_init(mem);

    /* Step 2: main loop, one source line at a time */
    while (fgets(raw_line, LINE_BUFFER_SIZE, in) != NULL) {
        char label[MAX_LABEL_LENGTH + 1];
        char token[MAX_LINE_LENGTH + 1];
        const char *after_label;
        const char *rest;
        Bool has_label;
        const OpcodeEntry *entry;

        line_number++;
        strip_newline(raw_line);

        /* lines over 80 chars need to be flagged as an error */
        if (strlen(raw_line) > MAX_LINE_LENGTH) {
            error_add(errors, line_number, "line is longer than %d characters", MAX_LINE_LENGTH);
            continue;
        }

        /* skip blank lines and comment lines (start with ';') */
        {
            const char *first_char = skip_whitespace(raw_line);
            if (*first_char == '\0' || *first_char == ';') {
                continue;
            }
        }

        /* check for a "label:" at the start of the line before
         * looking at the rest of it */
        after_label = try_parse_label(raw_line, label);
        has_label = (after_label != NULL) ? TRUE : FALSE;
        rest = has_label ? skip_whitespace(after_label) : raw_line;

        if (has_label && !is_valid_label_name(label)) {
            error_add(errors, line_number, "'%s' is not a valid label name", label);
            has_label = FALSE;
        } else if (has_label && is_reserved_word(label)) {
            error_add(errors, line_number,
                      "'%s' is an instruction/directive name, can't be used as a label", label);
            has_label = FALSE;
        }

        rest = first_token(rest, token);

        if (token[0] == '\0') {
            if (has_label) {
                error_add(errors, line_number, "label '%s' with nothing after it", label);
            }
            continue;
        }

        if (token[0] == '.') {
            /* it's a directive, not an instruction */
            if (strcmp(token, ".entry") == 0) {
                char name[MAX_LINE_LENGTH + 1];
                const char *after = first_token(rest, name);
                if (!is_valid_label_name(name)) {
                    error_add(errors, line_number, "'.entry' has an invalid label '%s'", name);
                } else if (has_extra_text(after)) {
                    error_add(errors, line_number, "'.entry' takes only one label");
                } else {
                    pending_entry_add(&pending_entries, name, line_number);
                }
            } else if (strcmp(token, ".extern") == 0) {
                char name[MAX_LINE_LENGTH + 1];
                const char *after = first_token(rest, name);
                Symbol *existing;
                if (!is_valid_label_name(name)) {
                    error_add(errors, line_number, "'.extern' has an invalid label '%s'", name);
                } else if (has_extra_text(after)) {
                    error_add(errors, line_number, "'.extern' takes only one label");
                } else {
                    existing = symbol_table_find(*symtab, name);
                    if (existing == NULL) {
                        symbol_table_add(symtab, name, 0, SYMBOL_EXTERNAL);
                    } else if (existing->kind != SYMBOL_EXTERNAL) {
                        error_add(errors, line_number,
                                  "'%s' is already defined locally, cannot also be extern", name);
                    } /* symbol already declared extern before, that's fine, just ignore it */
                }
            } else if (strcmp(token, ".db") == 0 || strcmp(token, ".dw") == 0
                       || strcmp(token, ".dh") == 0 || strcmp(token, ".asciz") == 0) {
                int data_offset = mem->data_length;
                if (has_label) {
                    if (symbol_table_find(*symtab, label) != NULL) {
                        error_add(errors, line_number, "symbol '%s' already defined", label);
                    } else {
                        symbol_table_add(symtab, label, data_offset, SYMBOL_DATA);
                    }
                }
                if (strcmp(token, ".db") == 0) {
                    handle_number_list_directive(rest, 1, mem, line_number, errors);
                } else if (strcmp(token, ".dw") == 0) {
                    handle_number_list_directive(rest, 4, mem, line_number, errors);
                } else if (strcmp(token, ".dh") == 0) {
                    handle_number_list_directive(rest, 2, mem, line_number, errors);
                } else {
                    handle_asciz_directive(rest, mem, line_number, errors);
                }
            } else {
                error_add(errors, line_number, "unknown directive '%s'", token);
            }
            continue;
        }

        /* not a directive, so it has to be an instruction */
        entry = opcode_lookup(token);
        if (entry == NULL) {
            error_add(errors, line_number, "unknown instruction '%s'", token);
            continue;
        }

        if (has_label) {
            if (symbol_table_find(*symtab, label) != NULL) {
                error_add(errors, line_number, "symbol '%s' already defined", label);
            } else {
                symbol_table_add(symtab, label, IC_INIT_ADDRESS + mem->code_length, SYMBOL_CODE);
            }
        }

        if (strcmp(token, "add") == 0 || strcmp(token, "sub") == 0 || strcmp(token, "and") == 0
            || strcmp(token, "or") == 0 || strcmp(token, "nor") == 0) {
            handle_r_arith(entry, rest, mem, line_number, errors);
        } else if (strcmp(token, "move") == 0 || strcmp(token, "mvhi") == 0 || strcmp(token, "mvlo") == 0) {
            handle_r_move(entry, rest, mem, line_number, errors);
        } else if (strcmp(token, "addi") == 0 || strcmp(token, "subi") == 0 || strcmp(token, "andi") == 0
                   || strcmp(token, "ori") == 0 || strcmp(token, "nori") == 0
                   || strcmp(token, "lb") == 0 || strcmp(token, "sb") == 0 || strcmp(token, "lw") == 0
                   || strcmp(token, "sw") == 0 || strcmp(token, "lh") == 0 || strcmp(token, "sh") == 0) {
            handle_i_arith(entry, rest, mem, line_number, errors);
        } else if (strcmp(token, "bne") == 0 || strcmp(token, "beq") == 0
                   || strcmp(token, "blt") == 0 || strcmp(token, "bgt") == 0) {
            handle_i_branch(entry, rest, mem, fixes, line_number, errors);
        } else if (strcmp(token, "jmp") == 0) {
            handle_j_target(entry, rest, mem, fixes, line_number, errors, TRUE);
        } else if (strcmp(token, "la") == 0 || strcmp(token, "call") == 0) {
            handle_j_target(entry, rest, mem, fixes, line_number, errors, FALSE);
        } else if (strcmp(token, "hlt") == 0) {
            int offset;
            if (has_extra_text(rest)) {
                error_add(errors, line_number, "'hlt' doesn't take any operands");
            } else {
                memory_image_add_code_word(mem, encode_j_type(entry->opcode, 0, 0), &offset);
            }
        }
    }

    fclose(in);

    /* Step 3: file's fully read now, so go resolve all the .entry
     * requests we were saving up */
    {
        PendingEntry *pe = pending_entries;
        while (pe != NULL) {
            Symbol *target = symbol_table_find(*symtab, pe->name);
            if (target == NULL) {
                error_add(errors, pe->line_number, "'.entry %s' refers to an undefined symbol", pe->name);
            } else if (target->kind == SYMBOL_EXTERNAL) {
                /* can't be both entry and extern */
                error_add(errors, pe->line_number,
                          "'%s' is declared extern, cannot also be entry", pe->name);
            } else {
                target->is_entry = TRUE;
            }
            pe = pe->next;
        }
        pending_entry_free(pending_entries);
    }

    /* Step 4: data symbols were stored as offsets from 0 so  now
     * that we know how big the code image ended up being, we  bump every
     * data symbol's address so it lines up with where the data
     * actually sits in memory  */
    symbol_table_shift_data_symbols(*symtab, IC_INIT_ADDRESS + mem->code_length);

    return error_list_has_errors(*errors) ? FALSE : TRUE;
}
