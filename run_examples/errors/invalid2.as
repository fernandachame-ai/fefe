; invalid2.as - demonstrates: duplicate label, register out of range,
; unknown instruction, and a line longer than 80 characters.
START:  add $1,$2,$3
START:  add $1,$2,$3
        add $99,$2,$3
        xyz $1,$2,$3
        ; this comment line is deliberately way way way way way way way way way way too long, over 80 chars for sure
