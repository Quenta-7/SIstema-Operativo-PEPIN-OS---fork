/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/kmalloc.c
 * Descripción: Asignación dinámica de memoria del kernel (kmalloc, kfree, ksbrk).
 *              Implementa un gestor de heap basado en bloques de memoria con
 *              encabezados (header chunks) y fusión de bloques contiguos en kfree.
 * ==============================================================================
 */

#include "types.h"
#include "lib.h"
#include "mm.h"
#include "kmalloc.h"

/*
 * Incrementa el límite de memoria asignada al heap del kernel solicitando
 * 'n' páginas de memoria física y mapeándolas en el espacio virtual.
 */
void *ksbrk(int n)
{
	struct kmalloc_header *chunk;
	char *p_addr;
	int i;

	/* Verificar que la nueva asignación no exceda el límite del heap del kernel */
	if ((kern_heap + (n * PAGESIZE)) > (char *) KERN_HEAP_LIM) {
		printk
		    ("PANIC: ksbrk(): no virtual memory left for kernel heap !\n");
		return (char *) -1;
	}

	chunk = (struct kmalloc_header *) kern_heap;

	/* Asignación de páginas físicas libres */
	for (i = 0; i < n; i++) {
		p_addr = get_page_frame();
		if (p_addr < 0) {
			printk
			    ("PANIC: ksbrk(): no free page frame available !\n");
			return (char *) -1;
		}

		/* Agregar mapeo en el directorio de páginas del kernel pd0 */
		pd0_add_page(kern_heap, p_addr, 0);

		kern_heap += PAGESIZE;
	}

	/* Marcar encabezado del nuevo bloque para kmalloc */
	chunk->size = PAGESIZE * n;
	chunk->used = 0;

	return chunk;
}

/*
 * Reserva dinámicamente un bloque de memoria de 'size' bytes en el heap del kernel.
 */
void *kmalloc(unsigned long size)
{
	unsigned long realsize;	/* Tamaño total requerido incluyendo encabezado */
	struct kmalloc_header *chunk, *other;

	/* Garantizar un tamaño mínimo por bloque */
	if ((realsize =
	     sizeof(struct kmalloc_header) + size) < KMALLOC_MINSIZE)
		realsize = KMALLOC_MINSIZE;

	/* 
	 * Buscar un bloque libre de tamaño adecuado recorriendo el heap
	 * desde el inicio (First Fit)
	 */
	chunk = (struct kmalloc_header *) KERN_HEAP;
	while (chunk->used || chunk->size < realsize) {
		if (chunk->size == 0) {
			printk
			    ("PANIC: kmalloc(): corrupted chunk on %x with null size (heap %x) !\nSystem halted\n",
			     chunk, kern_heap);
			asm("hlt");
		}

		/* Avanzar al siguiente bloque */
		chunk =
		    (struct kmalloc_header *) ((char *) chunk +
					       chunk->size);

		/* Si alcanzamos el extremo actual del heap, expandir con ksbrk */
		if (chunk == (struct kmalloc_header *) kern_heap) {
			if (ksbrk((realsize / PAGESIZE) + 1) < 0) {
				printk
				    ("PANIC: kmalloc(): no memory left for kernel !\nSystem halted\n");
				asm("hlt");
			}
		} else if (chunk > (struct kmalloc_header *) kern_heap) {
			printk
			    ("PANIC: kmalloc(): chunk on %x while heap limit is on %x !\nSystem halted\n",
			     chunk, kern_heap);
			asm("hlt");
		}
	}

	/* 
	 * Se encontró un bloque libre con tamaño suficiente (>= realsize).
	 * Dividir el bloque si el remanente es mayor que KMALLOC_MINSIZE.
	 */
	if (chunk->size - realsize < KMALLOC_MINSIZE)
		chunk->used = 1;
	else {
		other =
		    (struct kmalloc_header *) ((char *) chunk + realsize);
		other->size = chunk->size - realsize;
		other->used = 0;

		chunk->size = realsize;
		chunk->used = 1;
	}

	/* Retornar puntero a la zona de datos (después del encabezado) */
	return (char *) chunk + sizeof(struct kmalloc_header);
}

/*
 * Libera un bloque de memoria previamente reservado con kmalloc()
 * y fusiona bloques contiguos libres.
 */
void kfree(void *v_addr)
{
	struct kmalloc_header *chunk, *other;

	/* Obtener el encabezado del bloque */
	chunk =
	    (struct kmalloc_header *) (v_addr -
				       sizeof(struct kmalloc_header));
	chunk->used = 0;

	/* 
	 * Fusionar el bloque recién liberado con los bloques adyacentes si también están libres
	 */
	while ((other =
		(struct kmalloc_header *) ((char *) chunk + chunk->size))
	       && other < (struct kmalloc_header *) kern_heap
	       && other->used == 0)
		chunk->size += other->size;
}
