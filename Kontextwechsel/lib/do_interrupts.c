void do_data_abort()
{
	volatile int *p = (int *)0xFFFFFFFF;
	*p		= 161;
}
void do_prefetch_abort()
{
	asm volatile("bkpt");
}
void do_svc()
{
	asm volatile("svc 0");
}
void do_undef()
{
	asm volatile("udf 0");
}