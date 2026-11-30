.section .vectors, "ax"
.global vectors
vectors:
    b reset_handler
    b undefined_trampoline
    b svc_trampoline
    b prefetch_abort_trampoline
    b data_abort_trampoline
    b .
    b irq_trampoline
    b fiq_trampoline