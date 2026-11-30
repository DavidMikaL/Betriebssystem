#include <kernel/process.h>
#include <kernel.h>
#include <string.h>
#include <lib/kprintf.h>

static process_t processes[MAX_PROCESSES];

process_t *get_process(int pid)
{
	if (pid < 0 || pid >= MAX_PROCESSES) {
		kprintf("get_process: invalid process id %i\n", pid);
		return NULL;
	}
	return &processes[pid];
}

void processes_init(void)
{
	for (int i = 0; i < MAX_PROCESSES; i++) {
		get_process(i)->used	    = false;
		get_process(i)->num_threads = 0;
		get_process(i)->pid	    = -1;

		for (int j = 0; j < MAX_THREADS_PER_PROCESS; j++)
			get_process(i)->threads[j] = -1;
	}

	for (int i = 0; i < MAX_THREADS; i++) {
		set_assigned_process_id(i, -1);
	}

	for (int i = 0; i <= MAX_PROCESSES; i++) {
		memcpy(PA_USER_DATA_BASE_OF(i), ld_section_user_data, USER_DATA_SIZE);
		memset(PA_USER_BSS_BASE_OF(i), 0, USER_BSS_SIZE);
	}
}

int process_switch_address_space(int new_process_id)
{
	process_t *p = get_process(new_process_id);

	if (p == NULL || !p->used) {
		kprintf("process_switch_address_space: process %i is not in use\n", new_process_id);
		return -1;
	}

	mmu_set_l1_entry(VA_USER_DATA_BASE,
			 mmu_l1_section(p->data_physical_address, PERM_FULL_ACCESS, true, true));

	mmu_set_l1_entry(VA_USER_BSS_BASE,
			 mmu_l1_section(p->bss_physical_address, PERM_FULL_ACCESS, true, true));

	invalidate_tlb();
	return 0;
}

int process_allocate_process_slot()
{
	for (int pid = 0; pid < MAX_PROCESSES; pid++) {
		if (!get_process(pid)->used)
			return pid;
	}
	return -1;
}

void init_process_thread_stacks(process_t *p)
{
	for (int slot = 0; slot < MAX_THREADS_PER_PROCESS; slot++) {
		p->l2_stacks[slot][0] = mmu_l2_fault();

		for (int i = 1; i < 256; i++) {
			p->l2_stacks[slot][i] =
				mmu_l2_entry((void *)PA_USER_STACK_BASE_OF(p->pid, slot),
					     PERM_FULL_ACCESS, true);
		}
	}
}

void init_process_segments(process_t *p)
{
	mmu_set_l1_entry(VA_USER_DATA_BASE,
			 mmu_l1_section(p->data_physical_address, PERM_FULL_ACCESS, true, true));

	mmu_set_l1_entry(VA_USER_BSS_BASE,
			 mmu_l1_section(p->bss_physical_address, PERM_FULL_ACCESS, true, true));
	invalidate_tlb();
}

int process_allocate_thread_slot(int process_id)
{
	process_t *p = get_process(process_id);

	if (p == NULL) {
		kprintf("process_allocate_thread_slot: process %i is not in use\n", process_id);
		return -1;
	}

	for (int slot = 0; slot < MAX_THREADS_PER_PROCESS; slot++) {
		if (p->threads[slot] == -1)
			return slot;
	}
	return -1;
}

int process_add_thread(int process_id, int thread_id)
{
	process_t *p = get_process(process_id);

	if (p == NULL || !p->used) {
		kprintf("process_add_thread: process %i is not in use\n", process_id);
		return -1;
	}

	int slot = process_allocate_thread_slot(process_id);
	if (slot < 0) {
		return -1;
	}

	p->threads[slot] = thread_id;
	p->num_threads++;

	set_assigned_process_id(thread_id, process_id);

	return slot;
}

int process_create_process(int initial_thread_id)
{
	int pid = process_allocate_process_slot();
	if (pid < 0) {
		return -1;
	}

	process_t *p = get_process(pid);

	for (int i = 0; i < MAX_THREADS_PER_PROCESS; i++)
		p->threads[i] = -1;

	p->used			 = true;
	p->pid			 = pid;
	p->num_threads		 = 0;
	p->data_physical_address = PA_USER_DATA_BASE_OF(pid);
	p->bss_physical_address	 = PA_USER_BSS_BASE_OF(pid);

	init_process_segments(p);
	init_process_thread_stacks(p);

	int slot = process_add_thread(pid, initial_thread_id);
	if (slot < 0 || slot >= MAX_THREADS_PER_PROCESS) {
		kprintf("process_create_process: failed to add initial thread %i to process %i\n",
			initial_thread_id, pid);
		return -1;
	}

	return pid;
}

void process_destroy(int process_id)
{
	process_t *p = get_process(process_id);

	if (p == NULL || !p->used) {
		kprintf("process_destroy: process %i is not in use\n", process_id);
	}

	p->used	       = false;
	p->num_threads = 0;

	for (int i = 0; i < MAX_THREADS_PER_PROCESS; i++) {
		p->threads[i] = -1;
	}

	memcpy(ld_section_user_data, INITIAL_USER_DATA_BASE, USER_DATA_SIZE);
	memset(ld_section_user_bss, 0, USER_BSS_SIZE);
}

void process_thread_exit(int process_id, int thread_id)
{
	process_t *p = get_process(process_id);

	if (p == NULL || !p->used) {
		kprintf("process_thread_exit: process %i is not in use\n", process_id);
		return;
	}

	for (int slot = 0; slot < MAX_THREADS_PER_PROCESS; slot++) {
		if (p->threads[slot] == thread_id) {
			p->threads[slot] = -1;
			p->num_threads--;

			set_assigned_process_id(thread_id, -1);
			break;
		}

		if (slot == MAX_THREADS_PER_PROCESS - 1) {
			kprintf("process_thread_exit: thread %i not found in process %i\n",
				thread_id, process_id);
			return;
		}
	}

	if (p->num_threads <= 0) {
		process_destroy(process_id);
	}
}