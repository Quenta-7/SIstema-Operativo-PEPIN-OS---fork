/* console.h — virtualización de consola/terminal para los procesos.
 * un "terminal" es el dispositivo físico (teclado) compartido; cada proceso
 * tiene una "vconsole" con su buffer de entrada (inb), un flag de bloqueo
 * (inlock), su puntero de lectura (keypos) y su modo de trabajo (lineal sin
 * buffer, con buffer, o completamente buffered). */
#ifndef _CONSOLE_H
#define _CONSOLE_H

#define INBUFSIZE 4096	/* tamaño del buffer de entrada (línea). */

#ifndef __CONS__
#define __CONS__
struct terminal {			/* el terminal (dispositivo físico): */
	struct process *pread;		/* apunta al proceso que Lee de la consola. */
	struct process *pwrite;		/* apunta al proceso que escribe en la consola. */
};

struct vconsole {			/* consola VIRTUAL de un proceso: */
	struct terminal *term;		/* terminal al que está conectado. */
	char inb[INBUFSIZE];		/* buffer de entrada. */
	int inlock;			/* espera de entrada (1 = bloqueado). */
	int keypos;			/* puntero de lectura. */
	int mode;			/* sin buffer (0), con buffer (1), o furd (2). */
};
#endif

#ifdef __CONSOLE_C__		/* se instancia SÓLO en console.c: */
struct terminal *current_term;		/* el terminal en uso. */
#else
extern struct terminal *current_term;
#endif

void putc_console(char);		/* escribe un carácter en la consola. */

#endif /* _CONSOLE_H */
