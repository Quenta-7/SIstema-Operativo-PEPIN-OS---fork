/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/kmalloc.h
 * Descripción: Definición de estructuras y prototipos para el asignador dinámico
 *              de memoria del kernel (kmalloc, kfree, ksbrk).
 * ==============================================================================
 */

#ifndef __KMALLOC_H__
#define __KMALLOC_H__

#include "types.h"

/* Tamaño mínimo asignable por kmalloc (en bytes) */
#define KMALLOC_MINSIZE		16

/*
 * Encabezado de cada bloque de memoria asignado dinámicamente en el heap.
 */
struct kmalloc_header {
	unsigned long size:31;	/* Tamaño total del bloque (incluye encabezado) */
	unsigned long used:1;	/* Estado del bloque: 1 si está ocupado, 0 si está libre */
} __attribute__ ((packed));

/* Incrementa o decrementa el límite del heap del kernel */
void *ksbrk(int size);

/* Reserva un bloque de memoria de 'size' bytes en el heap del kernel */
void *kmalloc(unsigned long size);

/* Libera un bloque de memoria previamente reservado con kmalloc */
void kfree(void *ptr);

#endif /* __KMALLOC_H__ */
