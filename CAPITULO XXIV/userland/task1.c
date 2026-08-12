/* task1.c — Un pequeño programa de prueba de usuario: reserva memoria
 * (malloc), lanza "cat foo.txt", después "cat /tmp/bar.txt" mediante exec y
 * termina. Sirve para comprobar la creación/switch de procesos y las
 * syscalls de archivos. */
#include "libc/libc.h"
#include "libc/syscalls.h"
#include "libc/malloc.h"


int main(void)
{
	char **av;

	av = (char**) malloc(sizeof(char*) * 3);
	av[0] = (char*) malloc(4);
	strcpy(av[0], "cat");

	av[1] = (char*) malloc(8);
	strcpy(av[1], "foo.txt");
	av[2] = (char*) 0;
	exec(av[0], av);

	free(av[1]);
	av[1] = (char*) malloc(13);
	strcpy(av[1], "/tmp/bar.txt");
	exec(av[0], av);

	exit(0);

	return 0;
}

