#include "types.h"
#include "list.h"
#include "lib.h"
#include "io.h"
#include "process.h"
#include "kmalloc.h"
#include "mm.h"
#include "schedule.h"
#include "file.h"
#include "console.h"
#include "syscalls.h"


/* sys_open.c — sys_open(path): abre un archivo del sistema de ficheros y
 * devuelve un descriptor (fd). Lee el archivo entero a memoria (mmap) en el
 * arbol de file_cache y registra un "open_file" en la lista del proceso,
 * reutilizando descriptores libres o creando uno nuevo. */

int sys_open(char *path)
{
	u32 fd;			/* número de descriptor a devolver. */
	struct file *fp;	/* el nodo del árbol (cache) del archivo. */
	struct open_file *of;	/* para recorrer/crear descriptores. */

	if (!(fp = path_to_file(path))) {	/* resuelve la ruta a un struct file: */
		//// printk("DEBUG: sys_open(): can't open %s\n", path);
		return -1;				/* no se encontró. */
	}

	//// printk("DEBUG: sys_open(): process[%d] opening file %s\n", current->pid, fp->name);

	fp->opened++;			/* un proceso más lo tiene abierto. */

	if (!fp->inode)			/* lee el inode bajo demanda... */
		fp->inode = ext2_read_inode(fp->disk, fp->inum);

	/* Lectura del archivo completo (a un buffer temporal en memoria) */
	fp->mmap = ext2_read_file(fp->disk, fp->inode);

	/* 
	 * Busca un descriptor libre en la lista del proceso.
	 */
	fd = 0;
	if (current->fd == 0) {		/* es el primero: crea la lista. */
		current->fd = (struct open_file *) kmalloc(sizeof(struct open_file));
		current->fd->file = fp;
		current->fd->ptr = 0;		/* empieza por el comienzo. */
		current->fd->next = 0;
	} else {				/* ya hay descriptores: */
		of = current->fd;
		while (of->file && of->next) {	/* los recorre buscando un hueco... */
			of = of->next;
			fd++;
		}

		if (of->file == 0) {	/* reutiliza un descriptor previamente abierto */
			of->file = fp;
			of->ptr = 0;
		} else {		/* crea un nuevo descriptor al final: */
			of->next = (struct open_file *) kmalloc(sizeof(struct open_file));
			of->next->file = fp;
			of->next->ptr = 0;
			of->next->next = 0;
			fd++;
		}
	}

	return fd;			/* devuelve el descriptor (0 = primer fichero). */
}