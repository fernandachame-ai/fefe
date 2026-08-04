#ifndef MEMORY_IMAGE_H
#define MEMORY_IMAGE_H

#include "globals.h"

/* the two byte arrays the assembler fills in: instructions and data.
 * this is basically what ends up in the .ob file. memory is
 * little-endian, so multi byte values are stored low byte first. */
typedef struct {
    unsigned char code[MAX_CODE_BYTES];
    int code_length;   /* bytes used */
    unsigned char data[MAX_DATA_BYTES];
    int data_length;   /* bytes used  */
} MemoryImage;

/* resets both images to empty, call this before the first pass starts */
void memory_image_init(MemoryImage *mem);

/**
 * Appends one 32-bit instruction word to the code image.
 * @param mem the memory image
 * @param word the already-encoded instruction word
 * @param offset_out set to the byte offset the word was written at.
 *        we need this later if the second pass has to come back and
 *        patch part of this word, like filling in a label's address
 * @return TRUE on success, FALSE if the code image ran out of room
 */
Bool memory_image_add_code_word(MemoryImage *mem, unsigned long word, int *offset_out);

/* adds one byte to the data image. returns FALSE if it's full. */
Bool memory_image_add_data_byte(MemoryImage *mem, unsigned char byte);

/*
 * The next two functions are used by the second pass to go back and
 * fill in a field the first pass had to leave blank, because at the
 * time it depended on a label whose address wasn't known yet.
 * memory_image_patch_immediate is for branch instructions (16-bit
 * field), memory_image_patch_address is for jmp/la/call (25-bit
 * field).
 */
void memory_image_patch_immediate(MemoryImage *mem, int code_offset, long value);
void memory_image_patch_address(MemoryImage *mem, int code_offset, long value);

#endif
