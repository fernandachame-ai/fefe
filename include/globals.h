#ifndef GLOBALS_H
#define GLOBALS_H

/* This file holds all the global constants and shared types used
 * across the whole project */

/* C90 doesn't have a real bool type, so we make our own */
typedef enum {
    FALSE = 0,
    TRUE = 1
} Bool;


#define MAX_LINE_LENGTH 80    /* max chars in one source line */
#define MAX_LABEL_LENGTH 31   /* max chars in a label / macro name */
#define NUM_REGISTERS 32      /* registers $0 .. $31 */

#define IC_INIT_ADDRESS 100   /* first instruction is placed at this address */

/* Max size of the code/data image in bytes. */
#define MAX_CODE_BYTES 4096
#define MAX_DATA_BYTES 4096

#endif
