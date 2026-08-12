#include "types.h"
#include "lib.h"
#include "io.h"

/* 
 * do_syscalls — Despachador de llamadas al sistema (Syscalls) de PEPIN.
 * Llamado desde la rutina de interrupción de software int 0x30.
 * sys_num: Número de syscall pasada en el registro EAX.
 */
void do_syscalls(int sys_num)
{
	char *u_str;
	int i;

	/* Syscall 1: Imprimir una cadena de caracteres terminada en nulo */
	if (sys_num == 1) {
		/* Obtener la dirección del buffer de la cadena del registro EBX */
		asm("mov %%ebx, %0": "=m"(u_str) :);
		
		/* Temporización / delay para ralentizar la salida de texto */
		for (i = 0; i < 100000; i++);	
		
		cli;            /* Deshabilitar interrupciones antes de imprimir */
		printk(u_str);  /* Imprimir la cadena en la pantalla */
		sti;            /* Habilitar las interrupciones */
	} else {
		/* Caso de llamada al sistema no implementada */
		printk("unknown syscall %d\n", sys_num);
	}

	return;
}
