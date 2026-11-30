#include <stdint.h>
#include <kernel/thread.h>
#include <lib/list.h>
#include <stddef.h>
#include <lib/kprintf.h>
#include <lib/do_interrupts.h>
#include <arch/cpu/registers.h>
#include <lib/mem.h>

#define MAX_THREADS 32
#define STACK_SIZE  1024

list_node node_array[MAX_THREADS] = {};
TCB	  idle_thread;
bool	  not_available[MAX_THREADS] = {};

list_node running_queue;

extern char context_stacks_start[];

static uint32_t get_stack_top(int index)
{
	return (uint32_t)context_stacks_start + (index + 1) * STACK_SIZE;
}

void idle_thread_func()
{
	while (true) {
	}
}

void syscall_exit(void)
{
	do_svc();
}

#define USER_CPSR 0b10000;

void init_scheduler()
{
	running_queue.next = &running_queue;
	running_queue.prev = &running_queue;

	idle_thread.SP	 = (uint32_t)syscall_exit;
	idle_thread.LR	 = (uint32_t)idle_thread_func;
	idle_thread.PC	 = get_stack_top(MAX_THREADS);
	idle_thread.CPSR = USER_CPSR;
}

void scheduler_thread_create(void (*func)(void *), void *arg, uint32_t arg_size)
{
	int first_available_index = -1;
	for (int i = 0; i < MAX_THREADS; i++) {
		if (!not_available[i]) {
			first_available_index = i;
			not_available[i]      = true;
			break;
		}
	}

	if (first_available_index == -1) {
		kprintf("Could not create thread.");
		return;
	}

	uint32_t stack_top = get_stack_top(first_available_index);

	node_array[first_available_index].thread.state = READY;
	node_array[first_available_index].thread.regs[0] = stack_top;
	node_array[first_available_index].thread.LR    = (uint32_t)syscall_exit;
	node_array[first_available_index].thread.PC    = (uint32_t)func;
	node_array[first_available_index].thread.CPSR  = USER_CPSR;
	node_array[first_available_index].thread.SP    = stack_top;
	node_array[first_available_index].thread.index = first_available_index;

	memcpy((void *)stack_top, arg, arg_size);

	list_add_last(&running_queue, &node_array[first_available_index]);
}

void switch_context(struct cpu_registers *regs, TCB thread)
{
	asm volatile("msr sp_usr, %0\n"
		     "msr lr_usr, %1\n"
		     "msr spsr_cxsf, %2\n" ::"r"(thread.SP),
		     "r"(thread.LR), "r"(thread.CPSR));

	regs->lr  = thread.PC;
	regs->r0  = thread.regs[0];
	regs->r1  = thread.regs[1];
	regs->r2  = thread.regs[2];
	regs->r3  = thread.regs[3];
	regs->r4  = thread.regs[4];
	regs->r5  = thread.regs[5];
	regs->r6  = thread.regs[6];
	regs->r7  = thread.regs[7];
	regs->r8  = thread.regs[8];
	regs->r9  = thread.regs[9];
	regs->r10 = thread.regs[10];
	regs->r11 = thread.regs[11];
	regs->r12 = thread.regs[12];
}

void save_thread(TCB thread, struct cpu_registers *regs)
{
	asm volatile("mrs %0, sp_usr\n"
		     "mrs %1, lr_usr\n"
		     "mrs %2, SPSR\n"
		     : "=r"(thread.SP), "=r"(thread.LR), "=r"(thread.CPSR));

	thread.PC	= regs->lr;
	thread.regs[0]	= regs->r0;
	thread.regs[1]	= regs->r1;
	thread.regs[2]	= regs->r2;
	thread.regs[3]	= regs->r3;
	thread.regs[4]	= regs->r4;
	thread.regs[5]	= regs->r5;
	thread.regs[6]	= regs->r6;
	thread.regs[7]	= regs->r7;
	thread.regs[8]	= regs->r8;
	thread.regs[9]	= regs->r9;
	thread.regs[10] = regs->r10;
	thread.regs[11] = regs->r11;
	thread.regs[12] = regs->r12;
}

void destroy_thread(int running_thread)
{
	not_available[running_thread]		= false;
	node_array[running_thread].thread.state = FINNISHED;
	list_remove(&running_queue, &node_array[running_thread]);
}

void schedule_next_thread(struct cpu_registers *regs, bool running_ended)
{
	int running_thread     = -1;
	int first_ready_thread = -1;

    list_node * first = list_get_first(&running_queue);
    list_node * current = first;
	while (true) {
        if(first == nullptr)
        {
            break;
        }
		if (current->thread.state == RUNNING) {
			running_thread = current->thread.index;
		}
		if (current->thread.state == READY && first_ready_thread == -1) {
			first_ready_thread = current->thread.index;
		}
		if (running_thread != -1 && first_ready_thread != -1) {
			break;
		}

        current = current->next;
        if(current == first)
        {
            break;
        }
	}

	if (running_ended) {
		destroy_thread(running_thread);
        running_thread = -1;
	}

	if (running_thread == -1) {
		if (first_ready_thread == -1) {
			switch_context(regs, idle_thread);
			kprintf("\n");
		} else {
			switch_context(regs, node_array[first_ready_thread].thread);
			kprintf("\n");
		}
	} else {
		if (first_ready_thread == -1) {
			//keep running
			save_thread(node_array[running_thread].thread, regs);
		} else {
			save_thread(node_array[running_thread].thread, regs);

			node_array[running_thread].thread.state = READY;
			list_remove(&running_queue, &node_array[running_thread]);
			list_add_last(&running_queue, &node_array[running_thread]);

			switch_context(regs, node_array[first_ready_thread].thread);

			kprintf("\n");
		}
	}
}