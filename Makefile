CC = gcc
CFLAGS = -Wall -ansi -pedantic -Iinclude

SRC_DIR = src

SOURCES = $(SRC_DIR)/main.c \
          $(SRC_DIR)/macro.c \
          $(SRC_DIR)/filenames.c \
          $(SRC_DIR)/opcode_table.c \
          $(SRC_DIR)/symbol_table.c \
          $(SRC_DIR)/memory_image.c \
          $(SRC_DIR)/pending_fix.c \
          $(SRC_DIR)/errors.c \
          $(SRC_DIR)/first_pass.c \
          $(SRC_DIR)/second_pass.c \
          $(SRC_DIR)/output.c

OBJECTS = $(SOURCES:.c=.o)

assembler: $(OBJECTS)
	$(CC) $(CFLAGS) -o assembler $(OBJECTS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f assembler $(OBJECTS)

.PHONY: clean
