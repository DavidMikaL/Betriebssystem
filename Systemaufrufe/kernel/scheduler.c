#include <kernel/scheduler.h>

int	      sleep_timers[MAX_THREADS]	   = { 0 };
int	      getc_wait_queue[MAX_THREADS] = { 0 };
unsigned char getc_results[MAX_THREADS]	   = { 0 };

void scheduler_on_timer_tick()
{
	for (int i = MAX_THREADS - 1; i >= 0; i--) {
		if (sleep_timers[i] > 0) {
			sleep_timers[i]--;
			if (sleep_timers[i] == 0) {
				scheduler_add_to_ready_last(i);
			}
		}
	}
}

void clear_blocking_data(int id)
{
	sleep_timers[id]    = 0;
	getc_wait_queue[id] = 0;
	getc_results[id]    = 0;
}

[[gnu::weak]]
void syscall_exit(void)
{
	clear_blocking_data(scheduler_current());

	scheduler_end_current();

	while (1) {
		scheduler_round_robin(NULL);
	}
}