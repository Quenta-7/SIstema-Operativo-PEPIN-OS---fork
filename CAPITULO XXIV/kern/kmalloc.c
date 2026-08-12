#include "types.h"
#include "lib.h"
#include "mm.h"
#include "kmalloc.h"

/* kmalloc.c — asignador de memoria dinámica del núcleo.
 * Gestiona un "heap" (el rango [KERN_HEAP, KERN_HEAP_LIM]) dividido en bloques
 * encadenados. Se basa en el asignador de Doug Lea "buddy-less": cada bloque
 * lleva una cabecera (kmalloc_header) con su tamaño y un bit de "usado".
 * ksbrk() amplía el heap pidiendo páginas físicas; kmalloc() busca un bloque
 * libre y lo parte; kfree() lo devuelve y lo funde con el siguiente si es libre. */

/* ksbrk(n): hace CRECER el heap del núcleo en n páginas. Reserva n marcos
 * físicos, los mapea en el directorio del núcleo y devuelve el inicio del
 * nuevo bloque. Es la primitiva de "petición de memoria gruesa" de kmalloc. */
void *ksbrk(int n)
{
	struct kmalloc_header *chunk;
	char *p_addr;
	int i;

	/* Comprueba que no nos pasemos del tope del heap virtual del núcleo: */
	if ((kern_heap + (n * PAGESIZE)) > (char *) KERN_HEAP_LIM) {
		printk
		    ("PANIC: ksbrk(): no virtual memory left for kernel heap !\n");
		return (char *) -1;
	}

	/* El nuevo bloque empezará donde acaba el heap actual */
	chunk = (struct kmalloc_header *) kern_heap;

	/* Asigna n páginas físicas libres: */
	for (i = 0; i < n; i++) {
		p_addr = get_page_frame();		/* buscar una página física libre... */
		if (p_addr < 0) {
			printk
			    ("PANIC: ksbrk(): no free page frame available !\n");
			return (char *) -1;		/* agotada la RAM: no se puede crecer. */
		}

		/* La da de alta en el directorio de páginas del núcleo */
		pd0_add_page(kern_heap, p_addr, 0);

		kern_heap += PAGESIZE;			/* y avanzamos el puntero del heap. */
	}

	/* Deja la cabecera lista para kmalloc (tamaño y "libre") */
	chunk->size = PAGESIZE * n;
	chunk->used = 0;

	return chunk;
}

/* kmalloc(size): reserva un bloque de 'size' bytes y devuelve un puntero a su
 * zona de datos (tras la cabecera). Si encuentra un bloque libre, lo divide
 * (dejando la fracción sobrante como nuevo bloque libre); si no hay sitio,
 * crece el heap con ksbrk(). */
void *kmalloc(unsigned long size)
{
	unsigned long realsize;		/* tamaño total del bloque (cabecera + datos). */
	struct kmalloc_header *chunk, *other;

	/* Tamaño real: cabecera + lo pedido, con un mínimo (KMALLOC_MINSIZE) */
	if ((realsize =
	     sizeof(struct kmalloc_header) + size) < KMALLOC_MINSIZE)
		realsize = KMALLOC_MINSIZE;

	/* 
	 * Busca un bloque libre de al menos 'size' bytes recorriendo el HEAP
	 * del núcleo desde el principio
	 */
	chunk = (struct kmalloc_header *) KERN_HEAP;
	while (chunk->used || chunk->size < realsize) {	/* mientras esté usado o sea pequeño: */
		if (chunk->size == 0) {			/* cabecera corrupta (tamaño 0): */
			printk
			    ("PANIC: kmalloc(): corrupted chunk on %x with null size (heap %x) !\nSystem halted\n",
			     chunk, kern_heap);
			asm("hlt");			/* fatal. */
		}

		/* salta al siguiente bloque (encadenado por tamaño) */
		chunk =
		    (struct kmalloc_header *) ((char *) chunk +
					       chunk->size);

		if (chunk == (struct kmalloc_header *) kern_heap) {	/* llegamos al final del heap: */
			if (ksbrk((realsize / PAGESIZE) + 1) < 0) {	/* crécelo una página más... */
				printk
				    ("PANIC: kmalloc(): no memory left for kernel !\nSystem halted\n");
				asm("hlt");
			}
		} else if (chunk > (struct kmalloc_header *) kern_heap) {	/* later el derramó la: */
			printk
			    ("PANIC: kmalloc(): chunk on %x while heap limit is on %x !\nSystem halted\n",
			     chunk, kern_heap);
			asm("hlt");			/* contexto inconsistente. */
		}
	}

	/* 
	 * Hemos hallado un bloque libre con tamaño suficiente.
	 * Se trata el bloque para que cada uno cumpla el tamaño mínimo
	 */
	if (chunk->size - realsize < KMALLOC_MINSIZE)	/* sobraría muy poco: */
		chunk->used = 1;			/* no se divide: se marca entero usado. */
	else {						/* sobra suficiente: se SPLITO. */
		other =
		    (struct kmalloc_header *) ((char *) chunk + realsize);
		other->size = chunk->size - realsize;	/* resto como bloque libre... */
		other->used = 0;

		chunk->size = realsize;			/* la pieza justa pedida... */
		chunk->used = 1;			/* ...marcada como usada. */
	}

	kmalloc_used += realsize;			/* contabiliza el uso. */

	/* Devuelve un puntero a la zona de DANOS (justo tras la cabecera) */
	return (char *) chunk + sizeof(struct kmalloc_header);
}

/* kfree(p): libera el bloque que apunta v_addr. Lo marca como libre y lo
 * fusiona con el bloque siguiente si este también está libre (compactación). */
void kfree(void *v_addr)
{
	struct kmalloc_header *chunk, *other;

	/* Localiza la cabecera (v_addr nos apuntaba a la zona de datos) */
	chunk =
	    (struct kmalloc_header *) (v_addr -
				       sizeof(struct kmalloc_header));
	chunk->used = 0;		/* marcamos el bloque como libre. */

	kmalloc_used -= chunk->size;	/* resta lo liberado del contador. */

	/* 
	 * Funde el bloque recién libre con el siguiente si este también está
	 * libre (con el que queda y va recorriendo).
	 */
	while ((other =
		(struct kmalloc_header *) ((char *) chunk + chunk->size))
	       && other < (struct kmalloc_header *) kern_heap
	       && other->used == 0)
		chunk->size += other->size;		/* absorbe el siguiente bloque. */
}