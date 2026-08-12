#include "libc/libc.h"
#include "libc/syscalls.h"
#include "libc/malloc.h"


int main(void)
{
	char path[8];
	char *av[2];

	path[0]='t'; path[1]='a'; path[2]='s';
	path[3]='k'; path[4]='2'; path[5]=0;
	av[0] = &path[0];
	av[1] = (char*) 0;
	exec(av[0], av);

	exit(0);

	return 0;
}

