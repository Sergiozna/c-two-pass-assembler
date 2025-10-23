; line 7 and 8 in .am file illegal use of C and sz and undefined label
; file ps.as
.entry LIST 
.extern W 
.define sz = +2
.define C = -999
MAIN:	mov r3, LIST[sz]
LOOP: 	jmp W
not C
add label[2] , sz
	prn #-5
	mov STR[5], STR[2] 
	sub r1, r4
	cmp K, #sz
	bne W
L1: 	inc L3 
.entry LOOP
	bne LOOP 
END: hlt
.define len = 4
STR: .string "abcdef"
LIST: .data 6, -9, len
K: .data 22 
.extern L3