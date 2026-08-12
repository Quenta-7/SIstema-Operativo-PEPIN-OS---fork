#include "types.h"
#include "gdt.h"
#include "process.h"


/*
 * schedule — Planificador de procesos de Pepin OS.
 * Implementa un algoritmo Round-Robin básico. Guarda el contexto del proceso
 * actual (registros en la pila de interrupción), selecciona el siguiente proceso
 * activo y realiza la conmutación cargando su directorio de páginas (CR3) y ejecutando iret.
 */
void schedule(void) 
{
	u32* stack_ptr;
	u32 esp0, eflags;
	u16 ss, cs;

	/* Guarda en stack_ptr el puntero a los registros salvaguardados en el marco de pila del manejador */
	asm("mov (%%ebp), %%eax; mov %%eax, %0" : "=m" (stack_ptr) : );

	/* Si no hay ningún proceso activo pero hay procesos cargados, seleccionamos el primero */
	if (current == 0 && n_proc) {
		current = &p_list[0];
	}
	/* 
	 * Si solo hay un proceso activo (o ninguno), no conmutamos y retornamos directamente.
	 */
	else if (n_proc <= 1) {
		return;
	}
	/* Si hay al menos dos procesos, guardamos el contexto actual y rotamos al siguiente */
	else if (n_proc > 1) {
		/* Guardar el estado de los registros del proceso actual (extraído desde stack_ptr) */
		current->regs.eflags = stack_ptr[16];
		current->regs.cs  = stack_ptr[15];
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

		current->regs.esp = stack_ptr[17];
		current->regs.ss = stack_ptr[18];
		
		/* 
		 * El manejador de interrupción y la función schedule() empilan registros en la pila del kernel.
		 * Para evitar que la pila de Ring 0 crezca sin límite con cada llamada del planificador,
		 * recalculamos la cima de la pila limpia del kernel en Ring 0 (ESP0) y la actualizamos en el TSS.
		 */
		default_tss.esp0 = (u32) (stack_ptr + 19);

		/* Selección del nuevo proceso usando un Round-Robin simple */
		if (n_proc > current->pid + 1)
			current = &p_list[current->pid + 1];
		else 
			current = &p_list[0];
	}

	/* 
	 * Empila los registros críticos necesarios para el cambio de contexto (SS, ESP, EFLAGS, CS, EIP)
	 * y el puntero al proceso seleccionado. Luego salta a la función do_switch() en ensamblador (sched.asm).
	 */
	ss = current->regs.ss;
	cs = current->regs.cs;
	eflags = (current->regs.eflags | 0x200) & 0xFFFFBFFF; /* Asegura el bit IF=1 (interrupciones habilitadas) y limpia NT */
	esp0 = default_tss.esp0;
	
	asm("	mov %0, %%esp; \
		push %1; \
		push %2; \
		push %3; \
		push %4; \
		push %5; \
		push %6; \
		ljmp $0x08, $do_switch" \
		:: \
		"m" (esp0), \
		"m" (ss), \
		"m" (current->regs.esp), \
		"m" (eflags), \
		"m" (cs), \
		"m" (current->regs.eip), \
		"m" (current)
	);
}
