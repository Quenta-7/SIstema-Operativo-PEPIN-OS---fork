#include "lib.h"      /* memcpy para copiar el código de la tarea a memoria física */
#include "mm.h"       /* get_page_frame(), pd_create(), set_page_frame_used(), PAGESIZE */

/* __PLIST__ activa las definiciones reales de p_list, current, n_proc
 * Solo process.c define este símbolo; en los demás archivos son extern */
#define __PLIST__
#include "process.h"


/* load_task — Carga una tarea en memoria física y la registra en el planificador
 *
 * Parámetros:
 *   code_phys_addr → dirección física destino del código (ej: 0x200000 = 2 MB)
 *   fn             → puntero a la función C que contiene el código de la tarea
 *   code_size      → tamaño del código a copiar (ej: 0x2000 = 8 KB)
 */
void load_task(u32 * code_phys_addr, u32 * fn, unsigned int code_size)
{
	u32 page_base, kstack_base; /* Núm. de página base del código y base de la pila kernel */
	u32 *pd;                    /* Page Directory propio del nuevo proceso */
	int i;                      /* Índice para el bucle de reserva de páginas */

	/* Copia del código de la función de la tarea a la dirección de memoria física destino */
	memcpy((char *) code_phys_addr, (char *) fn, code_size);

	/* Reserva de páginas físicas en el bitmap — marca las páginas del código como ocupadas:
	 * page_base = code_phys_addr / PAGESIZE = número de la primera página del código */
	page_base = (u32) code_phys_addr / PAGESIZE;
	/* Reserva cada página que ocupa el código en el bitmap */
	for (i = 0; i < code_size / PAGESIZE; i++)
		set_page_frame_used(page_base + i); /* Marca la página page_base+i como usada */

	/* Crea el espacio de direcciones virtual del proceso:
	 * pd_create() asigna PD y PTs propios, mapeando code_phys_addr → USER_OFFSET (0x40000000) */
	pd = pd_create(code_phys_addr, code_size);

	/* Asigna una página de RAM para la pila de kernel exclusiva de este proceso:
	 * Cada proceso tiene su PROPIA pila kernel (4 KB) — evita que procesos mezclen sus pilas
	 * durante conmutaciones en medio de syscalls */
	kstack_base = (u32) get_page_frame(); /* Dirección física de la página asignada */
	/* Verifica que la pila kernel esté dentro del rango válido (< 4 MB mapeados) */
	if (kstack_base > 0x400000) {
		printk("not enough memory to create a kernel stack\n");
		return; /* Aborta sin registrar el proceso */
	}

	/* Inicializa la entrada del proceso en p_list[] usando n_proc como índice */
	p_list[n_proc].pid = n_proc;           /* PID = índice en la lista de procesos */
	p_list[n_proc].regs.ss = 0x33;         /* SS usuario: 0x33 = entrada 6 GDT ×8, RPL=3 (ring 3) */
	p_list[n_proc].regs.esp = 0x40000FF0;  /* ESP usuario: tope de pila en espacio virtual usuario
	                                          * 0x40000FF0 = USER_OFFSET + 4 KB - 16 bytes */
	p_list[n_proc].regs.eflags = 0x0;      /* EFLAGS inicial=0; switch_to_task activará IF=1 */
	p_list[n_proc].regs.cs = 0x23;         /* CS usuario: 0x23 = entrada 4 GDT ×8, RPL=3 (ring 3) */
	p_list[n_proc].regs.eip = 0x40000000;  /* EIP: el proceso comienza en USER_OFFSET (0x40000000) */
	p_list[n_proc].regs.ds = 0x2B;         /* DS usuario: 0x2B = entrada 5 GDT ×8, RPL=3 (ring 3) */
	p_list[n_proc].regs.es = 0x2B;         /* ES usuario (mismo selector que DS) */
	p_list[n_proc].regs.fs = 0x2B;         /* FS usuario */
	p_list[n_proc].regs.gs = 0x2B;         /* GS usuario */
	p_list[n_proc].regs.cr3 = (u32) pd;    /* CR3: dirección del Page Directory propio del proceso */

	p_list[n_proc].kstack.ss0 = 0x18;                      /* Selector pila kernel: 0x18 = ring 0 */
	p_list[n_proc].kstack.esp0 = kstack_base + PAGESIZE - 16; /* Tope de la pila kernel:
	                                                            * kstack_base + 4096 - 16 bytes */

	/* Inicializa registros de propósito general a 0 para un estado limpio al arrancar */
	p_list[n_proc].regs.eax = 0;
	p_list[n_proc].regs.ecx = 0;
	p_list[n_proc].regs.edx = 0;
	p_list[n_proc].regs.ebx = 0;

	p_list[n_proc].regs.ebp = 0;
	p_list[n_proc].regs.esi = 0;
	p_list[n_proc].regs.edi = 0;

	n_proc++; /* Incrementa el contador de procesos registrados */
}
