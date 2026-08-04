; valid2.as - exercises the R/I/J instructions and data directives
; not covered by valid1.as: sub/and/or/nor, andi/nori, lb/sb/lh/sh,
; mvhi/mvlo, jmp through a register, and .dw/.dh/.db together.
.extern EXTFUNC
START:  sub   $1,$2,$3
        and   $1,$2,$3
        or    $1,$2,$3
        nor   $1,$2,$3
        andi  $4,7,$5
        nori  $4,7,$5
        lb    $6,0,$7
        sb    $6,0,$7
        lh    $6,2,$7
        sh    $6,2,$7
        mvhi  $8,$9
        mvlo  $8,$9
        call  EXTFUNC
        jmp   $31
        hlt
NUMS:   .dw   100,-100,0
HALVES: .dh   1,2,3
BYTES:  .db   -1,0,1,127,-128
.entry  START
.entry  NUMS
