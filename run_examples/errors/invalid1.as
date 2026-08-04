; invalid1.as - demonstrates: an unknown instruction, and a register
; number that's out of range (valid registers are $0 to $31)
MAIN: add $3,$5,$9
      xyz $1,$2,$3
      bgt $1,$2,NOWHERE
      add $99,$2,$3
