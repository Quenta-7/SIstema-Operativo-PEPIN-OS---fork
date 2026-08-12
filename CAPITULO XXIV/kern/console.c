#include "screen.h"
#define __CONSOLE_C__
#include "console.h"
#include "process.h"

/* console.c — Escritura de caracteres en la consola de un proceso. La lógica
 * del teclado (interrupt.c) recoge scancodes y, vía putc_console(), los va
 * metiendo en el buffer de entrada (inb) del proceso que está leyendo, con el
 * comportamiento "cooked" que el modo defina: sin buffer (0), con buffer de
 * línea (1) o completamente buffered (2). El carácter llega cuando se pulsa
 * Intro (o se copia a la pantalla mientras tanto). */

/* 
 * putc_console(c): inyecta un carácter en la consola virtual del proceso
 * lector actual. Si no hay consola/lector, lo escribe directamente en la
 * memoria de vídeo (la consola por defecto). */
void putc_console(char c)
{
	struct process *p;	/* el proceso que está leyendo la consola. */

	/* En ausencia de consola, se escribe directamente en la memoria de vídeo */
	if (!current_term || !(p = current_term->pread) || p->state<1) {
		putcar(c);
		return;
	}

	if (p->console->mode == 0) {	/* Modo SIN buffer (aunque sea): */
		putcar(c);			/* muestra el carácter... */
		p->console->inb[0] = c;		/* ...lo deja en la entrada... */
		p->console->term->pread = 0;	/* ...libera el lector... */
		p->console->inlock = 0;		/* ...y desbloquea. */
	} else {			/* Modos CON buffer: */
		if (c == 8) {		/* backspace (borrar): */
			if (p->console->keypos) {		/* si hay algo que borrar: */
				p->console->inb[p->console->keypos--] = 0;	/* retrocede y anula... */
				if (p->console->mode == 1)
					putcar(c);			/* ...y borra en pantalla. */
			}
		}
		else if (c == 10) {	/* intro (salto de línea): */
			if (p->console->mode == 1)
				putcar(c);		/* lo muestra... */
			p->console->inb[p->console->keypos++] = c;	/* ...guarda el '\n'... */
			p->console->inb[p->console->keypos] = 0;	/* ...termina la línea... */
			p->console->term->pread = 0;		/* ...libera al lector... */
			p->console->inlock = 0;			/* ...y desbloquea: ya hay LÍNEA COMPLETA. */
			p->console->keypos = 0;			/* resetea el índice. */
		}
		else {			/* cualquier otra tecla: */
			if (p->console->mode == 1)
				putcar(c);		/* la pinta en pantalla... */
			p->console->inb[p->console->keypos++] = c;	/* ...y la guarda en el buffer. */
		}

	} 
}