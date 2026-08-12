/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/syscalls.c
 * Descripción: Despachador de llamadas al sistema (do_syscalls). Maneja las
 *              peticiones del usuario invocadas vía interrupción software (int 0x30).
 * ==============================================================================
 */

#include "types.h"
#include "lib.h"
#include "io.h"

/*
 * Procesa la llamada al sistema especificada en 'sys_num' (recibido desde EAX).
 *  - Syscall 1: Imprimir una cadena enviada por el proceso de usuario (EBX).
 *  - Syscall 2: Volcar el estado de registros guardados en la pila.
 */
void do_syscalls(int sys_num)
{
	char *u_str;
	u32 *pa;
	int i;

	if (sys_num == 1) {
		/* Obtener la dirección de la cadena almacenada en EBX */
		asm("mov %%ebx, %0": "=m"(u_str):);

		/* Pequeño retardo artificial */
		for (i = 0; i < 100000; i++);

		/* Proteger la sección crítica de impresión */
		cli;
		printk(u_str);
		sti;
	} else if (sys_num == 2) {
		/* Obtener el puntero al marco de pila */
		asm("mov %%ebp, %0": "=m"(pa):);
		printk("eax: %p ecx: %p edx: %p ebx: %p\n", pa[12], pa[11],
		       pa[10], pa[9]);
		printk("ds: %p esi: %p edi: %p\n", pa[4], pa[6], pa[5]);
		printk("ss: %p ebp: %p esp: %p\n", pa[17], pa[7], pa[16]);
		printk("cs: %p eip: %p\n", pa[14], pa[13]);

	} else {
		printk("unknown syscall %d\n", sys_num);
	}

	return;
}
