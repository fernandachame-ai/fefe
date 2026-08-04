; invalid3.as - demonstrates: a symbol declared extern after already
; being defined locally, an unterminated .asciz string, and an
; invalid number literal in a .db directive.
LOCAL:  add $1,$2,$3
.extern LOCAL
BAD:    .asciz "unterminated
        .db notanumber
