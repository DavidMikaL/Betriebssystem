    .global setup_stack_pointers
setup_stack_pointers:
    /* ldr r0,=svc_stack_start
    mov sp, r0
    already assigned in entry.S*/
    ldr r0,=sys_stack_start
	msr sp_usr, r0
	ldr r0,=irq_stack_start
	msr sp_irq, r0
	ldr r0,=abt_stack_start
	msr sp_abt, r0
	ldr r0,=und_stack_start
	msr sp_und, r0
    mov pc, lr