; invalid5.as - a symbol declared both .entry and .extern in the same
; file, which the booklet explicitly forbids.
.entry SHARED
.extern SHARED
MAIN:   add $1,$2,$3
        hlt
