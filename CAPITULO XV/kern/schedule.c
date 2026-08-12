#include "types.h"
#include "gdt.h"
#include "process.h"


/*
 * switch_to_task — Realiza la conmutación de contexto hacia la tarea 'n'.
 * mode: USERMODE (ejecución normal) o KERNELMODE (interrumpido durante syscall).
 */
void switch_to_task(int n, int mode)
{
	u32 kesp, eflags;
	u16 kss, ss, cs;

	current = &p_list[n];

	/* Actualizar el TSS de la CPU con la pila de kernel de la tarea entrante */
	default_tss.ss0 = current->kstack.ss0;
	default_tss.esp0 = current->kstack.esp0;

	/*
	 * Empilar los registros ss, esp, eflags, cs e eip requeridos por IRET.
	 * Posteriormente do_switch() restaura los registros generales,
	 * carga el CR3 del proceso destino y ejecuta IRET.
	 */
	ss = current->regs.ss;
	cs = current->regs.cs;
	eflags = (current->regs.eflags | 0x200) & 0xFFFFBFFF; /* Forzar interrupciones habilitadas (IF=1) */

	if (mode == USERMODE) {
		kss = current->kstack.ss0;
		kesp = current->kstack.esp0;
	} else {		/* KERNELMODE */
		kss = current->regs.ss;
		kesp = current->regs.esp;
	}

	/* Modificar la pila y saltar a do_switch (sched.asm) */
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

/*
 * schedule — Planificador Round-Robin del kernel.
 * Invocado en cada tic del reloj del sistema.
 */
void schedule(void)
{
	struct process *p;
	u32 *stack_ptr;

	/* Obtener un puntero a los registros respaldados en la pila */
	asm("mov (%%ebp), %%eax; mov %%eax, %0": "=m"(stack_ptr) : );

	/* Si no hay un proceso en ejecución y hay procesos cargados, activar el primero */
	if (current == 0 && n_proc) {
		switch_to_task(0, USERMODE);
	}
	/* Si solo hay un proceso registrado o ninguno, continuar la ejecución sin cambios */
	else if (n_proc <= 1) {
		return;
	}
	/* Si hay al menos dos procesos, realizar la conmutación al siguiente */
	else if (n_proc > 1) {
		/* Salvar el estado de registros de la tarea actual */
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

		/* Validar si el proceso fue interrumpido en espacio de usuario o kernel (syscall) */
		if (current->regs.cs != 0x08) {
			current->regs.esp = stack_ptr[17];
			current->regs.ss = stack_ptr[18];
		} else {	/* Interrumpido en syscall */
			current->regs.esp = stack_ptr[9] + 12;
			current->regs.ss = default_tss.ss0;
		}

		/* Guardar el estado actual de la pila de kernel */
		current->kstack.ss0 = default_tss.ss0;
		current->kstack.esp0 = default_tss.esp0;

		/* Elegir el siguiente proceso utilizando planificación Round-Robin */
		if (n_proc > current->pid + 1)
			p = &p_list[current->pid + 1];
		else
			p = &p_list[0];

		/* Conmutar a la nueva tarea */
		if (p->regs.cs != 0x08)
			switch_to_task(p->pid, USERMODE);
		else
			switch_to_task(p->pid, KERNELMODE);
	}
}
