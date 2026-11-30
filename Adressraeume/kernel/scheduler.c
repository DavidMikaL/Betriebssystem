#include <kernel/process.h>
#include <kernel.h>
#include <string.h>
#include <lib/kprintf.h>

static int assigned_process_id[MAX_THREADS];

static create_flag_t create_flag = CREATE_FROM_KERNEL;

static arg_storage_t thread_arg_storage[MAX_THREADS];

arg_storage_t *get_thread_arg_storage(int thread_id)
{
	if (thread_id < 0 || thread_id >= MAX_THREADS) {
		kprintf("get_thread_arg_storage: invalid thread id %i\n", thread_id);
		return NULL;
	}
	return &thread_arg_storage[thread_id];
}

void set_create_flag(create_flag_t flag)
{
	create_flag = flag;
}

create_flag_t get_create_flag()
{
	return create_flag;
}

void set_assigned_process_id(int thread_id, int process_id)
{
	if (thread_id < 0 || thread_id >= MAX_THREADS) {
		kprintf("set_assigned_process_id: invalid thread id %i\n", thread_id);
		return;
	}
	assigned_process_id[thread_id] = process_id;
}

int get_assigned_process_id(int thread_id)
{
	if (thread_id < 0 || thread_id >= MAX_THREADS) {
		return -1;
	}
	return assigned_process_id[thread_id];
}

void switch_thread_stack(int thread_id)
{
	if (thread_id < 0 || thread_id >= MAX_THREADS || get_assigned_process_id(thread_id) < 0 ||
	    get_assigned_process_id(thread_id) >= MAX_PROCESSES) {
		kprintf("switch_thread_stack: invalid thread id %i\n", thread_id);
		return;
	}
	process_t *p = get_process(get_assigned_process_id(thread_id));

	if (p == NULL || !p->used) {
		kprintf("switch_thread_stack: process %i is not in use for thread %i\n",
			get_assigned_process_id(thread_id), thread_id);
		return;
	}

	int slot = -1;
	for (slot = 0; slot < MAX_THREADS_PER_PROCESS; slot++) {
		if (p->threads[slot] == thread_id) {
			break;
		}
	}

	if (slot < 0 || slot >= MAX_THREADS_PER_PROCESS) {
		kprintf("switch_thread_stack: thread %i not found in its assigned process %i\n",
			thread_id, get_assigned_process_id(thread_id));
		return;
	}
	mmu_set_l1_entry((void *)(VA_USER_STACK_BASE), mmu_l1_l2_ptr(p->l2_stacks[slot], true));

	invalidate_tlb();
}

bool load_args_on_first_run(int thread_id)
{
	if (thread_id != -1 && !get_thread_arg_storage(thread_id)->initial &&
	    get_thread_arg_storage(thread_id)->first_run) {
		int pid = get_assigned_process_id(thread_id);
		if (pid < 0 || pid >= MAX_PROCESSES) {
			kprintf("load_args_on_first_run: invalid process id %i for thread %i\n",
				pid, thread_id);
			return false;
		}
		process_t *process = get_process(pid);
		if (process == NULL || !process->used) {
			kprintf("load_args_on_first_run: process %i is not in use for thread %i\n",
				pid, thread_id);
			return false;
		}
		int slot = -1;
		for (slot = 0; slot < MAX_THREADS_PER_PROCESS; slot++) {
			if (process->threads[slot] == thread_id) {
				break;
			}
		}

		if (slot < 0 || slot >= MAX_THREADS_PER_PROCESS) {
			kprintf("load_args_on_first_run: thread %i not found in its assigned process %i\n",
				thread_id, pid);
			return false;
		}

		scheduler_get_regs(thread_id)->sp = VA_USER_STACK_BASE + L1_SECTION_SIZE;
		arg_storage_t *s		  = get_thread_arg_storage(thread_id);

		if (s == NULL) {
			kprintf("load_args_on_first_run: failed to get argument storage for thread %i\n",
				thread_id);
			return false;
		}

		scheduler_copy_args(scheduler_get_regs(thread_id), s->arg_copy, s->arg_size);

		s->first_run = false;
		return s->new_process;
	} else if (thread_id != -1) {
		get_thread_arg_storage(thread_id)->initial = false;

		return get_thread_arg_storage(thread_id)->new_process;
	}

	return false;
}

void scheduler_on_schedule(int prev, int next)
{
	if (prev >= 0 && scheduler_get_state(prev) == FINISHED) {
		process_thread_exit(get_assigned_process_id(prev), prev);
	}

	if (next != -1) {
		switch_thread_stack(next);
	}

	if ((get_assigned_process_id(prev) != get_assigned_process_id(next) || (prev == -1)) &&
	    next != -1) {
		process_switch_address_space(get_assigned_process_id(next));
	}

	if (next != -1 && !get_thread_arg_storage(next)->initial &&
	    get_thread_arg_storage(next)->first_run) {
		bool new_process = load_args_on_first_run(next);

		if (new_process) {
			memcpy(VA_USER_DATA_BASE, INITIAL_USER_DATA_BASE, USER_DATA_SIZE);
			memset(VA_USER_BSS_BASE, 0, USER_BSS_SIZE);
		}

	} else if (next != -1) {
		get_thread_arg_storage(next)->initial = false;
	}
}

void store_args(int id, const void *arg, unsigned int arg_size, bool new_process)
{
	get_thread_arg_storage(id)->first_run = true;
	arg_storage_t *s		      = get_thread_arg_storage(id);

	s->first_run = true;
	s->arg_size  = arg_size;

	if (arg_size > 0) {
		memcpy(s->arg_copy, arg, arg_size);
	}
	s->new_process = new_process;
}

int scheduler_on_new(int id, struct registers *ctx, const void *arg, unsigned int arg_size,
		     [[maybe_unused]] unsigned int flags)
{
	int pid	 = -1;
	int slot = -1;
	switch (create_flag) {
	case CREATE_INITIAL:
		get_thread_arg_storage(id)->initial = true;
		[[fallthrough]];
	case CREATE_FROM_KERNEL:
		[[fallthrough]];
	case CREATE_PROCESS:
		pid  = process_create_process(id);
		slot = 0;
		if (pid < 0) {
			set_create_flag(CREATE_FROM_KERNEL);
			return -1;
		}
		break;
	case CREATE_THREAD:
		int parent_id = scheduler_current();
		pid	      = get_assigned_process_id(parent_id);
		slot	      = process_add_thread(pid, id);
		if (slot < 0) {
			set_create_flag(CREATE_FROM_KERNEL);
			return -1;
		}
		break;
	default:
		break;
	}

	store_args(id, arg, arg_size, create_flag == CREATE_PROCESS);
	set_create_flag(CREATE_FROM_KERNEL);

	ctx->sp = VA_USER_STACK_BASE + L1_SECTION_SIZE;
	scheduler_copy_args(ctx, arg, arg_size);
	return 0;
}