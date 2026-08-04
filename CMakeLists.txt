cmake_minimum_required(VERSION 3.10)
project(maman14 C)

# Match the real build requirement (gcc -Wall -ansi -pedantic, see Makefile).
# CMAKE_C_STANDARD 90 + extensions off corresponds to -std=c90 (same as -ansi).
set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -pedantic)

include_directories(include)

add_executable(assembler
        src/main.c
        src/macro.c
        src/filenames.c
        src/opcode_table.c
        src/symbol_table.c
        src/memory_image.c
        src/pending_fix.c
        src/errors.c
        src/first_pass.c
        src/second_pass.c
        src/output.c
)

# NOTE: this CMakeLists.txt is only here so CLion has something to build
# and debug against during development. The actual submission still goes
# through the real Makefile (gcc -Wall -ansi -pedantic) -- always do a
# final `make clean && make` check before submitting, don't rely on this
# CMake build alone.
