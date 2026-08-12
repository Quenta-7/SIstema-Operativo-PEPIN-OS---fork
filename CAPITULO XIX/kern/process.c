/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/process.c
 * Descripción: Creación y gestión de procesos (load_task). Configura el espacio
 *              de direcciones virtuales de usuario (0x40000000), la pila de usuario,
 *              la pila del kernel y los registros iniciales del PCB.
 * ==============================================================================
 */

#include "types.h"
#include "io.h"
#include "lib.h"
#include "mm.h"
#include "kmalloc.h"

#define __PLIST__
#include "process.h"

/*
 * Carga una nueva tarea/proceso en memoria.
 * 'fn': Puntero a la función o datos del binario en memoria.
 * 'code_size': Tamaño del código a cargar.
 * Devuelve el PID asignado al proceso.
 */
int load_task(char *fn, u32 code_size)
{
	struct page_directory *pd;
	struct page_list *pglist;
	struct page *kstack;

	char *v_addr;
	char *p_addr;
	char *ustack;

	int pid;
	int i;

	/* 
	 * Buscar un PID libre en la tabla de procesos p_list[]
	 */
	pid = 1;
	while (p_list[pid].state != 0 && pid++ < MAXPID);

	if (p_list[pid].state != 0) {
		printk("PANIC: not enough slot for processes\n");
		return 0;
	}

	/* Crear un directorio de páginas para el nuevo proceso */
	pd = pd_create();

	/* 
	 * Cambiar temporalmente CR3 al nuevo directorio de páginas para
	 * facilitar la configuración de mapeos de usuario a través de pd_add_page()
	 */
	asm("mov %0, %%eax; mov %%eax, %%cr3"::"m"(pd->base->p_addr));

	/* Asignación de páginas físicas para copiar el código del ejecutable */
	pglist = (struct page_list *) kmalloc(sizeof(struct page_list));
	pglist->page = 0;
	pglist->next = 0;
	pglist->prev = 0;

	i = 0;
	while (i < code_size) {
		/*
		 * Asignar páginas físicas en el espacio de usuario a partir de USER_OFFSET (0x40000000)
		 */
		p_addr = get_page_frame();
		v_addr = (char *) (USER_OFFSET + i);
		pd_add_page(v_addr, p_addr, PG_USER, pd);

		/* Registrar la página física y virtual reservada en la lista */
		pglist->page = (struct page *) kmalloc(sizeof(struct page));
		pglist->page->p_addr = p_addr;
		pglist->page->v_addr = v_addr;

		pglist->next = (struct page_list *) kmalloc(sizeof(struct page_list));
		pglist->next->page = 0;
		pglist->next->next = 0;
		pglist->next->prev = pglist;

		pglist = pglist->next;

		i += PAGESIZE;
	};

	/* Copiar el código del programa a la dirección virtual de usuario (0x40000000) */
	memcpy((char *) USER_OFFSET, fn, code_size);

	/* Crear la pila de usuario (USER_STACK) */
	ustack = get_page_frame();
	pd_add_page((char *) USER_STACK, ustack, PG_USER, pd);

	/* Crear la pila del kernel para este proceso en Anillo 0 */
	kstack = get_page_from_heap();

	n_proc++;

	p_list[pid].pid = pid;

	/* Inicializar los selectores de segmento y registros del procesador (Anillo 3) */
	p_list[pid].regs.ss = 0x33;                                     /* Selector de pila usuario */
	p_list[pid].regs.esp = USER_STACK + PAGESIZE - 16;              /* Puntero de pila usuario */
	p_list[pid].regs.eflags = 0x0;                                  /* Banderas iniciales */
	p_list[pid].regs.cs = 0x23;                                     /* Selector de código usuario */
	p_list[pid].regs.eip = 0x40000000;                              /* Punto de entrada inicial */
	p_list[pid].regs.ds = 0x2B;                                     /* Selector de datos usuario */
	p_list[pid].regs.es = 0x2B;
	p_list[pid].regs.fs = 0x2B;
	p_list[pid].regs.gs = 0x2B;

	p_list[pid].regs.cr3 = (u32) pd->base->p_addr;                 /* CR3 del proceso */

	p_list[pid].kstack.ss0 = 0x18;                                  /* Selector de pila kernel */
	p_list[pid].kstack.esp0 = (u32) kstack->v_addr + PAGESIZE - 16; /* Puntero de pila kernel */

	p_list[pid].regs.eax = 0;
	p_list[pid].regs.ecx = 0;
	p_list[pid].regs.edx = 0;
	p_list[pid].regs.ebx = 0;

	p_list[pid].regs.ebp = 0;
	p_list[pid].regs.esi = 0;
	p_list[pid].regs.edi = 0;

	p_list[pid].pd = pd;
	p_list[pid].pglist = pglist;

	p_list[pid].state = 1;                                          /* Estado listo / ejecutando */

	/* Restaurar CR3 al espacio del proceso actual */
	asm("mov %0, %%eax ;mov %%eax, %%cr3":: "m"(current->regs.cr3));

	return pid;
}
