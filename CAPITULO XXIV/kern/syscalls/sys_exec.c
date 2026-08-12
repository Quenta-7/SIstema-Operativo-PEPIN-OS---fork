#include "types.h"
#include "list.h"
#include "io.h"
#include "lib.h"
#include "file.h"
#include "process.h"

/* sys_exec.c — sys_exec(path, argv): lanza la ejecución de otro programa.
 * Resuelve la ruta del ejecutable, cuenta los argv (para argc) y llama a
 * load_task(), que crea un proceso nuevo y lo pone "listo". Como este núcleo
 * no libera al proceso padre, se comporta como un "fork+exec" simplificado:
 * el padre continúa y el hijo pasa a la cola del scheduler. Devuelve el pid. */

int sys_exec(char *path, char **argv)
{
	char **ap;		/* para recorrer argv... */
	int argc, pid;		/* ...y contar cuántos hay. */
struct file *fp;	/* el nodo (cache) del ejecutable. */

if (!(fp = path_to_file(path))) {	/* resuelve la ruta: */
		printk("DEBUG: sys_exec(): %s: command not found\n", path);
		return -1;			/* no existe tal comando. */
	}

	if (!fp->inode)			/* lee el inodo bajo demanda... */
		fp->inode = ext2_read_inode(fp->disk, fp->inum);

	ap = argv;			/* cuenta los argumentos: */
	argc = 0;
	while (*ap++) 
		argc++;

	cli;					/* sin interrupciones durante la carga... */
	pid = load_task(fp->disk, fp->inode, argc, argv);	/* ...crea y carga el nuevo proceso... */
	sti;					/* ...y se vuelve a la conmutación normal. */

	return pid;				/* el pid del proceso hijo. */
}