void do_data_abort()
{
	volatile int *p = (int *)0xFFFFFFFF;
	*p		= 161;
}
void do_prefetch_abort()
{
	asm volatile("bkpt");
}
void do_supervisor_call()
{
	asm volatile("svc 0");
}
void do_undefined_inst()
{
	asm volatile("udf 0");
}