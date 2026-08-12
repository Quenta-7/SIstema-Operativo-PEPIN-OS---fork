#include "libc.h"
#include "syscalls.h"

char *file = "/foo.txt";

int main(void)
{
	char buf[10];
	int fd;
	int n;

	write_console("task1: hello\n");

	fd = open(file);
	do {
		n = read(fd, buf, sizeof(buf));
		buf[n] = 0;
		write_console(buf);
	} while (n);

	close(fd);

	write_console("task1: goodbye\n");
	exit();

	/* never goes there */
	return 0;
}

