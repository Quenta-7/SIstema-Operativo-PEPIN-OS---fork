/* cat.c — Implementación de "cat" para usuario: lee los archivos pasados
 * como argumentos y escribe su contenido por la consola, bloque a bloque.
 * También demuestra el uso de las syscalls open/read/close y de malloc. */
#include "libc/libc.h"
#include "libc/syscalls.h"
#include "libc/malloc.h"

#define SIZE		512

int main(int argc, char **argv)		/* argc/argv llegan desde el shell. */
{
	char *buf, out[SIZE];
	int fd, n, i;

	if (-1 == (int) (buf = (char*) malloc(SIZE))) {
		console_write("error: malloc() failed\n");
		exit(1);
	}

	for (i=1 ; i<argc ; i++) {
		if (-1 == (fd = open(argv[i]))) {
			sprintf(out, "error: open() %s failed\n", argv[i]);
			console_write(out);
			free(buf);
		}

		else {
			do {
				if (-1 == (n = read(fd, buf, SIZE-1))) {
					console_write("error: read() failed\n");
					free(buf);
					break;
				}
				buf[n] = 0;
				console_write(buf);
			} while (n);

			close(fd);
		}
	}

	free(buf);

	exit(0);

	/* never goes there */
	return 0;
}

