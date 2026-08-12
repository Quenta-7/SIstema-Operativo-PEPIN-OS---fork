
void main(void)
{
	char *msg = "task2\n";
	int i;

	while (1) {
		asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30" :: "m" (msg));
		for (i=0;i<200000000;i++) ;
	}
}

