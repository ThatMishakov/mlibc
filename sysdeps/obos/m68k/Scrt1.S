.section .text
.global _start

.type _start, %function
.type main, %function
.type __mlibc_entry, %function

_start:
	move.l #0, %a6
	move.l %sp, %a0
	lea _GLOBAL_OFFSET_TABLE_@GOTPC(%pc), %a5
	move.l main@GOT(%a5), -(%sp)
	move.l %a0, -(%sp)
	jbsr __mlibc_entry@PLTPC

.section .note.GNU-stack,"",%progbits
