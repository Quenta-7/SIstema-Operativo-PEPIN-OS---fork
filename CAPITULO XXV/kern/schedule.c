#include "types.h"
#include "gdt.h"
#include "process.h"
#include "lib.h"
#include "mm.h"

/* schedule.c — El planificador de procesos (scheduler).
 * schedule() se llama desde el manejador del reloj; guarda el contexto del
 * proceso que en ese instante corre, elige al siguiente mediante un algoritmo
 * de ROBIN con una única cola, y llama a switch_to_task() que restaura al
 * nuevo proceso (apoyándose enteramente en do_switch(), sched.asm). */

/* 
 * switch_to_task(): Prepara la conmutación de tarea que ejecutará do_switch().
 * El primer parámetro (n) es el pid del proceso a cargar. El segundo (mode)
 * indica si el proceso que entra estaba en modo USUARIO o en modo NÚCLEO al
 * quedar interrumpido por el scheduler. El apilamiento de registros variará
 * entre las dos variantes (la CPU empuja ss/esp o no según el contexto). */
void switch_to_task(int n, int mode)
{
	u32 kesp, eflags;
	u16 kss, ss, cs;
	int sig;

	/* Empieza el cambio de proceso: pasa a ser el nuevo actual. */
	current = &p_list[n];

	/* Asegura que el CR3 que restaurará do_switch() sea siempre válido
	 * (el proceso 0/idle no tiene pd y usa el directorio del núcleo). */
	current->regs.cr3 = current->pd ? (u32) current->pd->base->p_addr : (u32) pd0;

	/* Traite les signaux */
	if ((sig = dequeue_signal(current->signal))) 
		handle_signal(sig);

	/* Carga en TSS la pila de núcleo del nuevo proceso (para que, en la
	 * siguiente interrupción, el procesador conmute a esa pila). */
	default_tss.ss0 = current->kstack.ss0;
	default_tss.esp0 = current->kstack.esp0;

	/* Si el proceso venía en modo usuario, el hardware ya empujó ss/esp en
	 * su pila; recuperamos entonces una serie de registros guardados para
	 * reconstruir el iret (ss, esp, eflags, cs, eip). Después do_switch()
	 * restaurará registros, volcará la tabla de páginas del nuevo proceso y
	 * hará la conmutación con iret. */
	ss = current->regs.ss;
	cs = current->regs.cs;
	eflags = (current->regs.eflags | 0x200) & 0xFFFFBFFF;	/* BIT 9 = IF (interrupciones) siempre a 1. */

	/* Prepara el cambio de PILA DE NÚCLEO (ss/esp válidos al ir a mode no user): */
	if (mode == USERMODE) {
		kss = current->kstack.ss0;	/* de usermode: usamos la pila de kernel del TSS. */
		kesp = current->kstack.esp0;
	} else {			/* KERNELMODE */
		kss = current->regs.ss;		/* de kernel: la pila guardada es la correcta. */
		kesp = current->regs.esp;
	}

	/* Ensamblador: fija la pila de núcleo, y según el modo apila o no ss/esp;
	 * acaba con un salto lejano a do_switch() (idor: restaura y hace el iret). */
	asm("	mov %0, %%ss; \
		mov %1, %%esp; \
		cmp %[KMODE], %[mode]; \
		je next; \
		push %2; \
		push %3; \
		next: \
		push %4; \
		push %5; \
		push %6; \
		push %7; \
		ljmp $0x08, $do_switch" 
		:: \
		"m"(kss), \
		"m"(kesp), \
		"m"(ss), \
		"m"(current->regs.esp), \
		"m"(eflags), \
		"m"(cs), \
		"m"(current->regs.eip), \
		"m"(current), \
		[KMODE] "i"(KERNELMODE), \
		[mode] "g"(mode)
	    );
}

/* schedule(): el llamado del reloj. Guarda el estado del proceso actual,
 * elige el siguiente listo y efectúa la conmutación (round-robin). */
void schedule(void)
{
	struct process *p;
	u32 *stack_ptr;
	int i, newpid;

	/* Guarda en stack_ptr el puntero a los registros que dejó la
	 * interrupción del reloj empujados en la pila. */
	asm("mov (%%ebp), %%eax; mov %%eax, %0": "=m"(stack_ptr):);

	/* Si no hay ningún proceso, no hay qué planificar */
	if (!n_proc) {
		return;
	}	/* Si hay un único proceso, se le deja a él solo: no se conmuta. */
	else if (n_proc == 1 && current->pid != 0) {
		return;
	}

	/* Si hay al menos dos procesos, se conmuta al siguiente: */
	else {
		/* Guarda todos los registros del proceso actual */
		current->regs.eflags = stack_ptr[16];
		current->regs.cs = stack_ptr[15];
		current->regs.eip = stack_ptr[14];
		current->regs.eax = stack_ptr[13];
		current->regs.ecx = stack_ptr[12];
		current->regs.edx = stack_ptr[11];
		current->regs.ebx = stack_ptr[10];
		current->regs.ebp = stack_ptr[8];
		current->regs.esi = stack_ptr[7];
		current->regs.edi = stack_ptr[6];
		current->regs.ds = stack_ptr[5];
		current->regs.es = stack_ptr[4];
		current->regs.fs = stack_ptr[3];
		current->regs.gs = stack_ptr[2];
		current->regs.cr3 = current->pd ? (u32) current->pd->base->p_addr : (u32) pd0;

		/* 
		 * Guarda el contenido ss, esp en el momento de la interrupción.
		 * Es necesario porque el procesador empuja (o no) esos valores
		 * según el contexto en que ocurra la interrupción.
		 */
		if (current->regs.cs != 0x08) {	/* en modo USUARIO: */
			current->regs.esp = stack_ptr[17];
			current->regs.ss = stack_ptr[18];
		} else {	/* en una llamada al sistema (kernel): */
			current->regs.esp = stack_ptr[9] + 12;	/* que vale &stack_ptr[17] */
			current->regs.ss = default_tss.ss0;
		}

		/* Guarda el TSS del proceso anterior */
		current->kstack.ss0 = default_tss.ss0;
		current->kstack.esp0 = default_tss.esp0;
	}

	/* Elección del siguiente proceso (round-robin simple): */
	newpid = 0;
	for (i = current->pid + 1; i < MAXPID && newpid == 0; i++) {	/* el siguiente tras el actual... */
		if (p_list[i].state == 1)
			newpid = i;
	}

	if (!newpid) {		/* si no hay, vuelve al principio (círculo): */
		for (i = 1; i < current->pid && newpid == 0; i++) {
			if (p_list[i].state == 1)
				newpid = i;
		}
	}

	p = &p_list[newpid];

	//// printk("DEBUG: prepare to switch to process: %d\n", p->pid); /*DEBUG*/
	//// printk("DEBUG: ss: %p, esp: %p, eip: %p\n", p->regs.ss, p->regs.esp, p->regs.eip); /*DEBUG*/

	/* Conmutación (al modo que le corresponda): */
	if (p->regs.cs != 0x08)
		switch_to_task(p->pid, USERMODE);
	else
		switch_to_task(p->pid, KERNELMODE);

}