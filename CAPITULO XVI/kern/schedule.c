#include "types.h"   /* Tipos básicos */
#include "gdt.h"     /* default_tss: para actualizar la pila kernel al conmutar */
#include "process.h" /* struct process, p_list[], current, n_proc, USERMODE, KERNELMODE */


/* switch_to_task — Conmuta la ejecución al proceso n
 *
 * Parámetros:
 *   n    → índice del proceso destino en p_list[]
 *   mode → USERMODE (proceso en ring 3) o KERNELMODE (interrumpido durante syscall ring 0)
 *
 * Actualiza el TSS con la pila kernel del proceso destino, prepara el stack
 * y salta a do_switch() (sched.asm) que restaura registros y ejecuta IRET.
 */
void switch_to_task(int n, int mode)
{
	u32 kesp, eflags; /* Pila kernel del proceso y EFLAGS con IF=1 */
	u16 kss, ss, cs;  /* Selectores de segmento kernel y usuario del proceso destino */

	current = &p_list[n]; /* Establece el proceso n como proceso en ejecución actual */

	/* charger tss — Actualiza el TSS con la pila kernel del proceso entrante:
	 * La CPU usará estos valores al recibir una interrupción desde ring 3,
	 * garantizando que cada proceso tenga su propia pila kernel sin mezclas */
	default_tss.ss0 = current->kstack.ss0;   /* Segmento de pila kernel del proceso */
	default_tss.esp0 = current->kstack.esp0; /* Tope de la pila kernel del proceso */

	/* 
	 * Empile les registres ss, esp, eflags, cs et eip necessaires a la
	 * commutation. Ensuite, la fonction do_switch() restaure les
	 * registres, la table de page du nouveau processus courant et commute
	 * avec l'instruction iret.
	 */
	ss = current->regs.ss;  /* Selector de pila usuario del proceso (ej: 0x33) */
	cs = current->regs.cs;  /* Selector de código usuario del proceso (ej: 0x23) */
	/* EFLAGS: activa IF=1 (bit 9 → interrupciones ON) y limpia NT=0 (bit 14 → no tarea anidada) */
	eflags = (current->regs.eflags | 0x200) & 0xFFFFBFFF;

	if (mode == USERMODE) {
		/* Modo usuario: usamos la pila KERNEL del proceso como base del cambio
		 * (la CPU irá aquí al recibir la próxima interrupción desde ring 3) */
		kss = current->kstack.ss0;   /* Segmento de pila kernel */
		kesp = current->kstack.esp0; /* Tope de pila kernel del proceso */
	} else {		/*KERNELMODE */
		/* Proceso interrumpido durante syscall (ring 0): usa su pila actual */
		kss = current->regs.ss;  /* Segmento actual (ya es ring 0) */
		kesp = current->regs.esp; /* ESP actual del proceso en ring 0 */
	}

	/* Prepara el stack y salta a do_switch() para restaurar el proceso:
	 *   SS  → nuevo segmento de pila kernel
	 *   ESP → pila kernel del proceso (kesp)
	 *   Si USERMODE: empila SS y ESP de usuario para el IRET
	 *   Empila EFLAGS, CS, EIP del proceso destino
	 *   Empila 'current' para que do_switch() cargue su CR3
	 *   ljmp $0x08, $do_switch → salta a sched.asm */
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

/* schedule — Planificador Round-Robin
 * Llamado por isr_clock_int() en cada tick del timer (IRQ 0).
 * Decide si conmutar y a qué proceso, y lo hace va switch_to_task().
 */
void schedule(void)
{
	struct process *p; /* Proceso candidato a ejecutarse a continuación */
	u32 *stack_ptr;    /* Puntero al área de registros salvados en la pila del manejador */

	/* Stocke dans stack_ptr le pointeur vers les registres sauvegardes —
	 * Obtiene el puntero al frame anterior de EBP para acceder a los registros
	 * que SAVE_REGS empujó antes de llamar a isr_clock_int → schedule */
	asm("mov (%%ebp), %%eax; mov %%eax, %0": "=m"(stack_ptr) : );

	/* Si il n'y a pas de processus charge et qu'au moins un est pret, on le charge —
	 * CASO 1: ningún proceso activo pero hay procesos cargados → arranca el primero */
	if (current == 0 && n_proc) {
		switch_to_task(0, USERMODE); /* Activa el proceso 0 en modo usuario */
	}
	/* 
	 * Si il y a un seul processus (qu'on laisse tourner) ou aucun
	 * processus, on retourne directement.
	 * CASO 2: 1 o 0 procesos → no hay nada que conmutar, retorna
	 */
	else if (n_proc <= 1) {
		return;
	}
	/* Si il y a au moins deux processus, on commute vers le suivant —
	 * CASO 3: 2+ procesos → guarda registros del actual y conmuta al siguiente */
	else if (n_proc > 1) {
		/* Sauver les registres du processus courant —
		 * Lee los registros salvados en la pila del manejador de interrupción.
		 * Layout del stack tras SAVE_REGS + call schedule:
		 *   [16]=EFLAGS, [15]=CS, [14]=EIP, [13]=EAX, [12]=ECX, [11]=EDX
		 *   [10]=EBX, [9]=ESP*, [8]=EBP, [7]=ESI, [6]=EDI
		 *   [5]=DS, [4]=ES, [3]=FS, [2]=GS */
		current->regs.eflags = stack_ptr[16]; /* EFLAGS del proceso interrumpido */
		current->regs.cs = stack_ptr[15];     /* CS: segmento código del proceso */
		current->regs.eip = stack_ptr[14];    /* EIP: instrucción donde se detuvo */
		current->regs.eax = stack_ptr[13];    /* Registros de propósito general */
		current->regs.ecx = stack_ptr[12];
		current->regs.edx = stack_ptr[11];
		current->regs.ebx = stack_ptr[10];
		current->regs.ebp = stack_ptr[8];
		current->regs.esi = stack_ptr[7];
		current->regs.edi = stack_ptr[6];
		current->regs.ds = stack_ptr[5];      /* Registros de segmento */
		current->regs.es = stack_ptr[4];
		current->regs.fs = stack_ptr[3];
		current->regs.gs = stack_ptr[2];

		/* Detecta si el proceso fue interrumpido en ring 3 (CS != 0x08)
		 * o durante una syscall en ring 0 (CS == 0x08):
		 * Si ring 3: la CPU empujó SS:ESP del usuario en la pila automáticamente
		 * Si ring 0 (syscall): SS:ESP NO están; se reconstruyen desde el TSS */
		if (current->regs.cs != 0x08) {
			current->regs.esp = stack_ptr[17]; /* ESP usuario (ring 3) */
			current->regs.ss = stack_ptr[18];  /* SS usuario (ring 3) */
		} else {	/* Interruption pendant un appel systeme — interrupción durante syscall */
			current->regs.esp = stack_ptr[9] + 12; /* ESP ajustado al frame de la syscall */
			current->regs.ss = default_tss.ss0;    /* Segmento de pila kernel */
		}

		/* Sauver le tss — Guarda la pila kernel actual del proceso en su propia estructura */
		current->kstack.ss0 = default_tss.ss0;   /* Segmento de pila kernel actual */
		current->kstack.esp0 = default_tss.esp0; /* Tope actual de la pila kernel */

		/* Choix du nouveau processus (un simple roundrobin) — elige el siguiente proceso:
		 * Si hay un proceso con PID mayor, lo toma; si es el último, vuelve al 0 */
		if (n_proc > current->pid + 1)
			p = &p_list[current->pid + 1]; /* Siguiente proceso en la lista */
		else
			p = &p_list[0]; /* Round-robin: vuelve al primer proceso */

		/* Commutation — conmuta al proceso siguiente:
		 * Si su CS != 0x08: estaba en ring 3 → USERMODE
		 * Si su CS == 0x08: estaba en ring 0 (syscall) → KERNELMODE */
		if (p->regs.cs != 0x08)
			switch_to_task(p->pid, USERMODE);
		else
			switch_to_task(p->pid, KERNELMODE);
	}
}
