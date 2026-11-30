#include <kernel.h>
#include <lib/kprintf.h>
#include <user/main.h>

extern char kernel_data_start[];

void read_kernel_data(void)
{
	volatile int x = (unsigned int)*kernel_data_start;
	(void)x;
}

extern char kernel_text_start[];

void read_kernel_text(void)
{
	volatile char x = *((volatile char *)kernel_text_start);
	(void)x;
}

extern char fiq_stack_ptr[];

void read_kernel_stack(void)
{
	volatile int x = *((volatile int *)fiq_stack_ptr);
	(void)x;
}

#define TIMER_BASE (0x7E003000 - 0x3F000000)

void read_mmio(void)
{
	volatile unsigned int x = *((volatile unsigned int *)TIMER_BASE);
	(void)x;
}

void read_invalid_addr(void)
{
	volatile int x = *((volatile int *)0xABCDEF00);
	(void)x;
}