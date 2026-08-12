#include "types.h"
#include "list.h"
#include "lib.h"
#include "io.h"
#include "process.h"
#include "kmalloc.h"
#include "mm.h"
#include "schedule.h"
#include "file.h"

/* sys_exit.c — sys_exit(status): Cierra y libera TODOS los recursos de un
 * proceso que ha terminado: sus páginas de memoria (pglist), sus ficheros
 * abiertos (fd), su consola, su pila de núcleo y su directorio de páginas
 * + tablas. Después deja de ser el actual y pasa el control a la tarea 0. */

void sys_exit(int status) 
{
	u16 kss;			/* selectores/pila para la tarea segundo. */
	u32 kesp;
	struct list_head *p, *n;	/* para recorrer pglist con seguridad. */
	struct page *pg;		/* cada página a liberar. */
	struct open_file *fd, *fdn;	/* ficheros abiertos y su siguiente. */
	static char *kstack_addr;	/* dirección de la pila de núcleo (saveada). */
	static struct page_directory *proc_pd;	/* PD del proceso (saveado). */

	//// printk("DEBUG: sys_exit(): process[%d] exit\n", current->pid);     /* DEBUG */

	n_proc--;			/* ya hay un proceso menos. */
	current->state = 0;		/* nadie más lo verá como usable. */

	/* 
	 * Liberación de los recursos de memoria asignados al proceso:
	 *   - las páginas del código ejecutable
	 *   - la pila de usuario
	 *   - la pila de núcleo
	 *   - el directorio y las tablas de páginas
	 */

	/* Libera las páginas que ocupa el proceso (todas las suyas) */
	list_for_each_safe(p, n, &current->pglist) {
		pg = list_entry(p, struct page, list);
		release_page_frame(pg->p_addr);		/* devuelve el marco físico... */
		list_del(p);
		kfree(pg);				/* ...y su struct. */
	}

	/* Libera la lista de ficheros abiertos */
	fd = current->fd;
	while (fd) {
		/* Libera el archivo si ya ningún proceso lo usa */
		fd->file->opened--;
		if (fd->file->opened == 0) {		/* contador a 0: nadie lo usa: */
			kfree(fd->file->mmap);		/* suelta el buffer leído... */
			fd->file->mmap = 0;
		}

		fdn = fd->next;			/* pasa al siguiente descriptor... */
		kfree(fd);			/* ...y suelta el actual. */
		fd = fdn;
	}

	/* Libera la consola */
	kfree(current->console);
	current->console = 0;

	/* Guarda DIRECTO en las variables static ANTES de cambiar de pila,
	 * para poder seguir usándolas tras liberar la pila de núcleo. */
	proc_pd = current->pd;
	kstack_addr = (char *) (((u32) current->kstack.esp0) & 0xFFFFF000);	/* alineada a página de la kstack. */

	/* Libera la PILA DE NÚCLEO: primero cambia a la pila de la tarea 0
	 * (antes de tocar la que está en uso) y luego libera esa página. */
	kss = p_list[0].regs.ss;
	kesp = p_list[0].regs.esp;
	asm("mov %0, %%ss; mov %1, %%esp; mov %1, %%ebp;"::"m"(kss), "m"(kesp));	/* cambia a la pila de la tarea 0. */
	release_page_from_heap(kstack_addr);

	/* Libera el directorio de páginas y sus tablas */
	asm("mov %0, %%eax; mov %%eax, %%cr3"::"m"(pd0));	/* pasa al pgdir del núcleo antes de liberar. */
	pd_destroy(proc_pd);

	switch_to_task(0, KERNELMODE);	/* la "tarea 0" (idle) continúa. */
}