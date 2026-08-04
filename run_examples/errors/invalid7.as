;file invalid7.as
;checks macro-stage errors: reserved-word macro name, extra text
;after the macro name, and extra text after mcroend

mcro add
la      val1
mcroend

mcro GEN_MAC extra
la      val1
mcroend garbage

MAIN:   add     $1,$2,$3
        hlt
