#include "types.h"
#include "lib.h"
#include "io.h"

void do_syscalls(int sys_num)
{
	char *u_str;
	u32 *pa;
	int i;

	if (sys_num == 1) {
	      asm("mov %%ebx, %0": "=m"(u_str):);

		for (i = 0; i < 100000; i++);	/* temporisation */

		cli;
		printk(u_str);
		sti;
	} else if (sys_num == 2) {
	      asm("mov %%ebp, %0": "=m"(pa):);
		printk("eax: %p ecx: %p edx: %p ebx: %p\n", pa[12], pa[11],
		       pa[10], pa[9]);
		printk("ds: %p esi: %p edi: %p\n", pa[4], pa[6], pa[5]);
		printk("ss: %p ebp: %p esp: %p\n", pa[17], pa[7], pa[16]);
		printk("cs: %p eip: %p\n", pa[14], pa[13]);


	} else {
		printk("unknown syscall %d\n", sys_num);
	}

	return;
}
