	.text
	.globl _start
_start:
	movem.l %d2-%d7/%a2-%a6,-(%sp)
	jsr cstart
	movem.l (%sp)+,%d2-%d7/%a2-%a6
	rts
| LONG callonstack(struct StackSwapStruct *s, LONG (*f)(void))
	.globl callonstack
callonstack:
	movem.l %d2/%a2-%a3/%a6,-(%sp)
	move.l 20(%sp),%a3
	move.l 24(%sp),%a2
	move.l 4.w,%a6
	move.l %a3,%a0
	jsr -732(%a6)
	jsr (%a2)
	move.l %d0,%d2
	move.l 4.w,%a6
	move.l %a3,%a0
	jsr -732(%a6)
	move.l %d2,%d0
	movem.l (%sp)+,%d2/%a2-%a3/%a6
	rts
