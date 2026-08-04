; valid3.as - a small counting loop, combining a macro, a forward
; branch (beq to DONE, defined later), a backward branch (jmp to
; LOOP, defined earlier), and a repeated external call.
.extern PRINT
mcro PRINTIT
    call PRINT
mcroend

COUNT: .dw 5
MAIN:  la    COUNT
       lw    $2,0,$0
LOOP:  beq   $2,$0,DONE
       PRINTIT
       subi  $2,1,$2
       jmp   LOOP
DONE:  hlt
.entry MAIN
