/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/schedule.c
 * Descripción: Algoritmo de planificación Round-Robin (schedule) y conmutación
 *              de tareas (switch_to_task). Guarda y restaura registros de contexto
 *              y la configuración del TSS.
 * ==============================================================================
 */

#include "types.h"
#include "gdt.h"
#include "process.h"
#include "lib.h"
#include "mm.h"

/* 
 * Prepara la conmutación de tarea efectuada finalmente por do_switch().
 * 'n': PID del nuevo proceso a ejecutar.
 * 'mode': USERMODE o KERNELMODE según el contexto en el que fue interrumpido.
 */
void switch_to_task(int n, int mode)
{
	u32 kesp, eflags;
	u16 kss, ss, cs;

	/* Actualizar el puntero global 'current' al nuevo proceso */
	current = &p_list[n];

	/* Actualizar el TSS del kernel con la pila de Anillo 0 del nuevo proceso */
	default_tss.ss0 = current->kstack.ss0;
	default_tss.esp0 = current->kstack.esp0;

	/* 
	 * Empilar los registros SS, ESP, EFLAGS, CS y EIP necesarios para el iret.
	 * Posteriormente do_switch() cargará el resto de registros y el CR3.
	 */
	ss = current->regs.ss;
	cs = current->regs.cs;
	eflags = (current->regs.eflags | 0x200) & 0xFFFFBFFF;  /* Habilitar interrupciones (IF = 1) */

	/* Preparar la conmutación a la pila de nivel kernel correspondiente */
	if (mode == USERMODE) {
		kss = current->kstack.ss0;
		kesp = current->kstack.esp0;
	} else {			/* KERNELMODE */
		kss = current->regs.ss;
		kesp = current->regs.esp;
	}

	asm("	mov %0, %%ss; \
		mov %1, %%esp; \
		cmpl %[KMODE], %[mode]; \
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

/*
 * Función del planificador de tareas (Scheduler).
 * Guarda los registros del proceso en ejecución y selecciona mediante un
 * algoritmo Round-Robin el siguiente proceso listo (state == 1).
 */
void schedule(void)
{
	struct process *p;
	u32 *stack_ptr;
	int i, newpid;

	/* Obtener el puntero al marco de pila con los registros guardados */
	asm("mov (%%ebp), %%eax; mov %%eax, %0": "=m"(stack_ptr):);

	/* Si no hay procesos registrados, retornar inmediatamente */
	if (!n_proc) {
		return;
	}

	/* Si sólo hay un proceso activo (distinto del proceso 0), mantenerlo */
	else if (n_proc == 1 && current->pid != 0) {
		return;
	}

	/* Guardar el estado del proceso actual */
	else {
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

		/* 
		 * Guardar los registros de pila (SS, ESP) empilados por la CPU según
		 * si la interrupción ocurrió en modo usuario o kernel.
		 */
		if (current->regs.cs != 0x08) {	/* Modo usuario */
			current->regs.esp = stack_ptr[17];
			current->regs.ss = stack_ptr[18];
		} else {	/* Durante una llamada al sistema / kernel */
			current->regs.esp = stack_ptr[9] + 12;
			current->regs.ss = default_tss.ss0;
		}

		/* Preservar la pila kernel en el TSS */
		current->kstack.ss0 = default_tss.ss0;
		current->kstack.esp0 = default_tss.esp0;
	}

	/* Algoritmo Round-Robin para elegir el siguiente proceso */
	newpid = 0;
	for (i = current->pid + 1; i < MAXPID && newpid == 0; i++) {
		if (p_list[i].state == 1)
			newpid = i;
	}

	if (!newpid) {
		for (i = 1; i < current->pid && newpid == 0; i++) {
			if (p_list[i].state == 1)
				newpid = i;
		}
	}

	p = &p_list[newpid];

	/* Efectuar la conmutación según el privilegio del nuevo proceso */
	if (p->regs.cs != 0x08)
		switch_to_task(p->pid, USERMODE);
	else
		switch_to_task(p->pid, KERNELMODE);

}
