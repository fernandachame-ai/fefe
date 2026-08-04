#include <stdlib.h>
#include <string.h>

#include "filenames.h"

char *replace_extension(const char *filename, const char *new_ext) {
    size_t len = strlen(filename);
    size_t base_len = len;
    size_t ext_len = strlen(new_ext);
    char *result;

    if (len >= 3 && strcmp(filename + len - 3, ".as") == 0) {
        base_len = len - 3;
    }

    result = (char *)malloc(base_len + ext_len + 1);
    if (result == NULL) {
        return NULL;
    }
    strncpy(result, filename, base_len);
    result[base_len] = '\0';
    strcat(result, new_ext);
    return result;
}
