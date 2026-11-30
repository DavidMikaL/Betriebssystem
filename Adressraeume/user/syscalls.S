#include <user/syscalls.h>

.macro SYSCALL name id
.global \name
\name:
	push {r7,lr}
	mov r7, #(\id)
	svc #0
	pop {r7, pc}
.endm

SYSCALL syscall_exit SYSCALL_ID_EXIT
SYSCALL syscall_getc SYSCALL_ID_GETC
SYSCALL syscall_putc SYSCALL_ID_PUTC
SYSCALL syscall_sleep SYSCALL_ID_SLEEP
SYSCALL syscall_create_thread SYSCALL_ID_CREATE_THREAD
SYSCALL syscall_create_process SYSCALL_ID_CREATE_PROCESS