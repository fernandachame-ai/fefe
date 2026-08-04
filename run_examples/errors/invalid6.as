;file invalid6.as
;checks: reserved-word labels, bad comma syntax, out-of-range
;directive values, extra operands, and trailing junk after operands

add:    add     $1,$2,$3
GOOD:   .db     1,,2
BAD2:   .db     ,5
BAD3:   .db     500
        hlt     $9
        jmp     GOOD extra
