.section .text
	.global _start

	.type _start, %function
	.type main, %function
	.type __mlibc_entry, %function

_start:
	move.l #0, %a6
	move.l %sp, %a0
	move.l #main, -(%sp)
	move.l %a0, -(%sp)
	jsr __mlibc_entry

	.section .note.GNU-stack,"",%progbits