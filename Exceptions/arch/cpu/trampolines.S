.global undefined_trampoline
.global svc_trampoline
.global prefetch_abort_trampoline
.global data_abort_trampoline
.global irq_trampoline
.global fiq_trampoline
.global reset_handler

reset_handler:
    ldr sp, =0x8000
    b .

undefined_trampoline:
    sub lr, lr, #4
    push {r0 - r12, lr}
    mov r0, sp
    bl handle_und

svc_trampoline:
    sub lr, lr, #4
    push {r0 - r12, lr}
    mov r0, sp
    bl handle_svc

prefetch_abort_trampoline:
    sub lr, lr, #4
    push {r0 - r12, lr}
    mov r0, sp
    bl handle_pfa

data_abort_trampoline:
    sub lr, lr, #8
    push {r0 - r12, lr}
    mov r0, sp
    bl handle_dfa

irq_trampoline:  
    sub lr, lr, #4
    push {r0-r12, lr}

    and r0, sp, #4//check alignment
    sub sp, sp, r0
    push {r0, lr}
    
    mov r0, sp
    bl irq_handler

    pop {r0, lr}//restore alignment
    add sp, sp, r0

    pop {r0-r12, lr}
    subs pc, lr, #0

fiq_trampoline:
    b .