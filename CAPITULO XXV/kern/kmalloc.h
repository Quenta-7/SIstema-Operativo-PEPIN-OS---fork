/* kmalloc.h — API del asignador de memoria dinámica del núcleo.
 * kmalloc()/kfree() gestionan bloques en el heap del núcleo y ksbrk() lo
 * amplía a base de páginas. La cabecera de cada bloque guarda el tamaño
 * y el flag de "usado" en un campo de 32 bits (31 + 1). */
#include "types.h"

#define KMALLOC_MINSIZE		16	/* tamaño mínimo de un bloque. */

struct kmalloc_header {			/* cabecera con la que se precede cada bloque: */
	unsigned long size:31;		/* tamaño total del registro (bloqueo). */
	unsigned long used:1;		/* ¿está usado (1) o libre (0)? */
} __attribute__ ((packed));

void *ksbrk(int);			/* amplía el heap del núcleo (en páginas). */
void *kmalloc(unsigned long);		/* reserva un bloque. */
void kfree(void *);			/* libera un bloque. */
