#include <string.h>

#include "memory_image.h"

void memory_image_init(MemoryImage *mem) {
    memset(mem->code, 0, sizeof(mem->code));
    mem->code_length = 0;
    memset(mem->data, 0, sizeof(mem->data));
    mem->data_length = 0;
}

Bool memory_image_add_code_word(MemoryImage *mem, unsigned long word, int *offset_out) {
    int offset = mem->code_length;

    if (offset + 4 > MAX_CODE_BYTES) {
        return FALSE;
    }

    /* little-endian: least significant byte first */
    mem->code[offset]     = (unsigned char)( word        & 0xFF);
    mem->code[offset + 1] = (unsigned char)((word >> 8)  & 0xFF);
    mem->code[offset + 2] = (unsigned char)((word >> 16) & 0xFF);
    mem->code[offset + 3] = (unsigned char)((word >> 24) & 0xFF);

    mem->code_length += 4;
    *offset_out = offset;
    return TRUE;
}

Bool memory_image_add_data_byte(MemoryImage *mem, unsigned char byte) {
    if (mem->data_length >= MAX_DATA_BYTES) {
        return FALSE;
    }
    mem->data[mem->data_length] = byte;
    mem->data_length += 1;
    return TRUE;
}

/* branch instructions (bne/beq/blt/bgt) keep their 16-bit immediate
 * field in the low 16 bits of the word. we read the 4 bytes back
 * into one number, clear those bits, OR in the new value, and write
 * the bytes back out. */
void memory_image_patch_immediate(MemoryImage *mem, int code_offset, long value) {
    unsigned long word;

    word = (unsigned long)mem->code[code_offset]
         | ((unsigned long)mem->code[code_offset + 1] << 8)
         | ((unsigned long)mem->code[code_offset + 2] << 16)
         | ((unsigned long)mem->code[code_offset + 3] << 24);

    word &= ~0xFFFFUL;
    word |= ((unsigned long)value) & 0xFFFF;

    mem->code[code_offset]     = (unsigned char)( word        & 0xFF);
    mem->code[code_offset + 1] = (unsigned char)((word >> 8)  & 0xFF);
    mem->code[code_offset + 2] = (unsigned char)((word >> 16) & 0xFF);
    mem->code[code_offset + 3] = (unsigned char)((word >> 24) & 0xFF);
}

/* same idea, but for jmp/la/call, which keep a 25-bit address in the
 * low bits of the word instead of a 16-bit immediate. */
void memory_image_patch_address(MemoryImage *mem, int code_offset, long value) {
    unsigned long word;

    word = (unsigned long)mem->code[code_offset]
         | ((unsigned long)mem->code[code_offset + 1] << 8)
         | ((unsigned long)mem->code[code_offset + 2] << 16)
         | ((unsigned long)mem->code[code_offset + 3] << 24);

    word &= ~0x1FFFFFFUL;
    word |= ((unsigned long)value) & 0x1FFFFFF;

    mem->code[code_offset]     = (unsigned char)( word        & 0xFF);
    mem->code[code_offset + 1] = (unsigned char)((word >> 8)  & 0xFF);
    mem->code[code_offset + 2] = (unsigned char)((word >> 16) & 0xFF);
    mem->code[code_offset + 3] = (unsigned char)((word >> 24) & 0xFF);
}
