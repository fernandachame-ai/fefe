; valid4.as - a macro used twice, plus a couple of basic instructions
MAIN: add $3, $5, $2
mcro M1
	move $2, $3
	add $1, $2, $3
mcroend
L1: ori $2, 5, $3
M1
E1: mvhi $2, $3
M1
.entry L1
