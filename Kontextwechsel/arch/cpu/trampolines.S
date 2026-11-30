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

    mov     r1, sp
    and     r0, r1, #7
    sub     sp, sp, r0
    push    {r0}

    mov r0, sp
    bl handle_und
    
    pop {r0-r12, lr}
    subs pc, lr, #0

svc_trampoline:
    sub lr, lr, #4
    push {r0 - r12, lr}

    mov     r1, sp
    and     r0, r1, #7
    sub     sp, sp, r0
    push    {r0}
    
    mov r0, sp
    bl handle_svc
    
    pop {r0-r12, lr}
    subs pc, lr, #0

prefetch_abort_trampoline:
    sub lr, lr, #4
    push {r0 - r12, lr}

    mov     r1, sp
    and     r0, r1, #7
    sub     sp, sp, r0
    push    {r0}

    mov r0, sp
    bl handle_pfa

    pop {r0-r12, lr}
    subs pc, lr, #0

data_abort_trampoline:
    sub lr, lr, #8
    push {r0 - r12, lr}

    mov     r1, sp
    and     r0, r1, #7
    sub     sp, sp, r0
    push    {r0}

    mov r0, sp
    bl handle_dfa

    pop     {r0}
    add     sp, sp, r0

    pop {r0-r12, lr}
    subs pc, lr, #0

irq_trampoline:  
    sub lr, lr, #4
    push {r0-r12, lr}

    mov     r1, sp
    and     r0, r1, #7
    sub     sp, sp, r0
    push    {r0}

    mov     r0, sp
    bl      irq_handler

    pop     {r0}
    add     sp, sp, r0

    pop {r0-r12, lr}
    subs pc, lr, #0


fiq_trampoline:
    b .

    