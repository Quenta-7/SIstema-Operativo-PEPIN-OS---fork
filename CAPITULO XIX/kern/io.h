/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/io.h
 * Descripción: Macros e instrucciones de ensamblador en línea para operaciones
 *              de Entrada/Salida en puertos I/O x86 (inb, outb, inw, outw, cli, sti).
 * ==============================================================================
 */

#ifndef __IO_H__
#define __IO_H__

#include "types.h"

/* Deshabilita las interrupciones en el procesador (instrucción cli) */
#define cli asm("cli"::)

/* Habilita las interrupciones en el procesador (instrucción sti) */
#define sti asm("sti"::)

/* Escribe un byte (8 bits) en el puerto I/O especificado */
#define outb(port,value) \
	asm volatile ("outb %%al, %%dx" :: "d" (port), "a" (value));

/* Escribe un byte en un puerto I/O agregando un pequeño retardo de E/S */
#define outbp(port,value) \
	asm volatile ("outb %%al, %%dx; jmp 1f; 1:" :: "d" (port), "a" (value));

/* Lee un byte (8 bits) desde el puerto I/O especificado */
#define inb(port) ({    \
	unsigned char _v;       \
	asm volatile ("inb %%dx, %%al" : "=a" (_v) : "d" (port)); \
        _v;     \
})

/* Escribe una palabra de 16 bits en el puerto I/O especificado */
#define outw(port,value) \
	asm volatile ("outw %%ax, %%dx" :: "d" (port), "a" (value));

/* Lee una palabra de 16 bits desde el puerto I/O especificado */
#define inw(port) ({		\
	u16 _v;			\
	asm volatile ("inw %%dx, %%ax" : "=a" (_v) : "d" (port));	\
        _v;			\
})

#endif /* __IO_H__ */
