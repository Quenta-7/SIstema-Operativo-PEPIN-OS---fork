#include "types.h"
#include "lib.h"

/*
 * do_syscalls — Despachador de llamadas al sistema (Syscalls) en modo kernel.
 * Parámetro:
 *   sys_num: Número de syscall solicitado (guardado en EAX).
 *            EBX contiene el puntero a la cadena en el espacio de usuario.
 */
void do_syscalls(int sys_num)
{
	char *u_str;

	/* Syscall 1: Imprimir mensaje del usuario */
	if (sys_num == 1) {
		/* Obtener el puntero al mensaje directamente desde EBX */
		asm("mov %%ebx, %0": "=m"(u_str) :);
		printk(u_str);
	} else {
		printk("unknown syscall %d\n", sys_num);
	}

	return;
}
