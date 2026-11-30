#include <user/syscalls.h>

.global syscall_exit
syscall_exit:
    mov r7, #SYSCALL_ID_EXIT
    svc #0

.global syscall_create_thread
syscall_create_thread:
    mov r7, #SYSCALL_ID_CREATE
    svc #0
    bx lr

.global syscall_getc
syscall_getc:
    mov r7, #SYSCALL_ID_GETC
    svc #0
    bx lr

.global syscall_putc
syscall_putc:
    mov r7, #SYSCALL_ID_PUTC
    svc #0
    bx lr

.global syscall_sleep
syscall_sleep:
    mov r7, #SYSCALL_ID_SLEEP
    svc #0
    bx lr

.global syscall_undefined
syscall_undefined:
    mov r7, #SYSCALL_ID_UNDEF
    svc #0