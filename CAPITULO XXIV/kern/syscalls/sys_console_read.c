#include "types.h"
#include "lib.h"
#include "process.h"
#include "console.h"

/* sys_console_read.c — sys_console_read(buf): lectura de una LÍNEA desde el
 * teclado (la consola asociada al proceso). Espera a que la consola se libere,
 * se registra como el lector actual de la terminal, y se queda BLOQUEADO
 * hasta que el manejador de teclado haya completado una línea (inlock==0).
 * Entonces copia la línea (inb) al buffer del usuario y devuelve su longitud. */

int sys_console_read(char *ubuf)
{
		if (!current->console->term) {		/* sin terminal asignado: */
			printk("DEBUG: sys_console_read(): process without term\n");
			return -1;
		}

		/* Se bloquea si la consola ya está en uso (espera turno) */
		while (current_term->pread);

		current->console->term->pread = current;	/* se marca como lector actual. */
		current->console->inlock = 1;			/* activa el "bloqueo por línea". */

		/* Bloquea hasta que el buffer del usuario esté lleno (se haya pulsado Intro) */
		while (current->console->inlock == 1);

		strcpy(ubuf, current->console->inb);	/* copia la línea al usuario. */

		return strlen(ubuf);
}