; invalid4.as - a branch instruction targeting an external symbol.
; This is a second-pass-only error: the first pass sees nothing wrong
; since it doesn't know yet whether TARGET is external.
.extern TARGET
MAIN:   add $1,$2,$3
        bgt $1,$2,TARGET
        hlt
