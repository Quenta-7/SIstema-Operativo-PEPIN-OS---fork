#include "libc.h"
#include "syscalls.h"

int main(void)
{
	char s[512];
	int i, j;

	write_console("task2: hello\n");

	for (i=0;i<3;i++) {
		sprintf(s, "task2: %d\n", i);
		write_console(s);
		for(j=0;j<1000000;j++);
	}

	write_console("task2: goodbye\n");

	exit();

	return 0;
}

