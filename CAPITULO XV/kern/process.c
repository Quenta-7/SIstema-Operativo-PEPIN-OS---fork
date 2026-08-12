#include "lib.h"
#include "mm.h"

#define __PLIST__
#include "process.h"


/*
 * load_task — Copia el código de una tarea de usuario a memoria física y lo registra.
 * code_phys_addr: Dirección física destino del código de la tarea.
 * fn: Puntero de la función en C con el código de la tarea.
 * code_size: Tamaño a copiar.
 */
void load_task(u32 * code_phys_addr, u32 * fn, unsigned int code_size)
{
	u32 page_base, pages, kstack_base;
	u32 *pd;
	int i;

	/* Copiar el código a la dirección física especificada */
	memcpy((char *) code_phys_addr, (char *) fn, code_size);

	/* Actualizar el bitmap de páginas de memoria */
	page_base = (u32) PAGE(code_phys_addr);

	if (code_size % PAGESIZE)
		pages = code_size / PAGESIZE + 1;
	else
		pages = code_size / PAGESIZE;

	for (i = 0; i < pages; i++)
		set_page_frame_used(page_base + i);

	/* Crear el directorio y las tablas de páginas correspondientes */
	pd = pd_create(code_phys_addr, code_size);

	/* Reservar una página física para la pila de kernel de la tarea */
	kstack_base = (u32) get_page_frame();
	if (kstack_base > 0x400000) {
		printk("not enough memory to create a kernel stack\n");
		return;
	}

	/* Inicialización de los registros del proceso en p_list */
	p_list[n_proc].pid = n_proc;
	p_list[n_proc].regs.ss = 0x33;         /* Selector de pila de usuario (ring 3) */
	p_list[n_proc].regs.esp = 0x40001000;  /* ESP inicial de usuario */
	p_list[n_proc].regs.eflags = 0x0;      /* EFLAGS (las interrupciones se habilitan en switch_to_task) */
	p_list[n_proc].regs.cs = 0x23;         /* Selector de código de usuario (ring 3) */
	p_list[n_proc].regs.eip = 0x40000000;  /* EIP de inicio de usuario (USER_OFFSET) */
	p_list[n_proc].regs.ds = 0x2B;         /* Selectores de datos de usuario (ring 3) */
	p_list[n_proc].regs.es = 0x2B;
	p_list[n_proc].regs.fs = 0x2B;
	p_list[n_proc].regs.gs = 0x2B;
	p_list[n_proc].regs.cr3 = (u32) pd;    /* Cargar CR3 con el directorio propio del proceso */

	p_list[n_proc].kstack.ss0 = 0x18;                  /* SS0 del TSS: selector de pila del kernel */
	p_list[n_proc].kstack.esp0 = kstack_base + PAGESIZE; /* ESP0 del TSS: tope de la pila del kernel */

	/* Limpiar registros de propósito general */
	p_list[n_proc].regs.eax = 0;
	p_list[n_proc].regs.ecx = 0;
	p_list[n_proc].regs.edx = 0;
	p_list[n_proc].regs.ebx = 0;

	p_list[n_proc].regs.ebp = 0;
	p_list[n_proc].regs.esi = 0;
	p_list[n_proc].regs.edi = 0;

	n_proc++; /* Incrementar contador de procesos registrados */
}
