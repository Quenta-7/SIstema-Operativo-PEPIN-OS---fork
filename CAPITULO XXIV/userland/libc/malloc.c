#include "syscalls.h"

#define __MALLOC__
#include "malloc.h"

/* malloc.c — Asignador de memoria dinámica en el espacio de USUARIO
 * (el "heap" del proceso). Trabaja sobre bloques encadenados con una cabecera
 * (malloc_header); cuando no queda sitio en la porción, amplía el heap con
 * sbrk() (sys_sbrk). Libre() marca los bloques y los fusiona con el que le
 * sigue si también están libres (a nivel usuario). */

void* malloc(unsigned long size)
{
	unsigned long realsize;		/* tamaño total (cabecera + datos). */
	unsigned long i;
	struct malloc_header *bl, *newbl;	/* bloque encontrado y el de división. */

	realsize = sizeof(struct malloc_header) + size;		/* redondea el tamaño... */
	if ((i = realsize % MALLOC_MINSIZE)) {			/* ...a un múltiplo del mínimo: */
		realsize = realsize - i + MALLOC_MINSIZE;
	}

	/* 
	 * Busca un bloque libre de 'size' octetos recorriendo todos los bloques
	 * del heap desde el principio
	 */
	if (b_heap == 0) {	/* Primera llamada: hay que crear el heap. */
		if ((b_heap = sbrk(realsize)) == (char*) -1)	/* pide memoria al sistema. */
			return (char*) -1;			/* no hay. */

		e_heap = b_heap + realsize;

		bl = (struct malloc_header *) b_heap;		/* crea el primer bloque... */
		bl->size = realsize;
		bl->used = 0;			/* ...libre. */
	}
	else {
		bl = (struct malloc_header *) b_heap;

		while (bl->used || bl->size < realsize) {	/* mientras esté usado o sea pequeño: */
			bl = (struct malloc_header *) ((char *) bl + bl->size);		/* saltamos al siguiente bloque. */

			if (bl == (struct malloc_header *) e_heap) {	/* al llegar al tope: */
				if ((e_heap = sbrk(realsize)) < 0) {	/* extiende el heap... */
					return (char*) -1;
				}
				else {				/* ...y crea el bloque nuevo: */
					bl = (struct malloc_header *) e_heap;
					bl->size = realsize;
					bl->used = 0;
					e_heap += realsize;
				}
			} else if (bl > (struct malloc_header *) e_heap) {
				return (char *) -1;	/* BUG ! */	/* se pasó del heap: incoherente. */
			}
		}
	}

	/* 
	 * Hemos hallado un bloque libre con tamaño suficiente.
	 * Se procura que cada bloque tenga un tamaño mínimo
	 */
	if (bl->size - realsize < MALLOC_MINSIZE) {	/* cuadra justo: */
		bl->used = 1;				/* se marca entero usado. */
	} else {					/* sobra: se divide el bloque: */
		newbl = (struct malloc_header *) ((char *) bl + realsize);
		newbl->size = bl->size - realsize;	/* el sobrante como bloque libre... */
		newbl->used = 0;

		bl->size = realsize;			/* ...y la parte usada. */
		bl->used = 1;
	}
	
	/* devuelve un puntero a la zona de DATOS (tras la cabecera) */
	return (char *) bl + sizeof(struct malloc_header);
}
	
void free(char *v_addr)			/* libera el bloque que apunta v_addr. */
{
	struct malloc_header *bl, *nextbl;

	/* Calcula el inicio del bloque (resta la cabecera) */
	bl = (struct malloc_header *) (v_addr - sizeof(struct malloc_header));

	/* 
	 * Fusiona el bloque recién librado con el siguiente si ese también
	 * está libre (combinación en cadena).
	 */
	while ((nextbl = (struct malloc_header *) ((char *) bl + bl->size))
             && nextbl < (struct malloc_header *) e_heap
	     && nextbl->used == 0) 
			bl->size += nextbl->size;		/* absorbe el bloque siguiente... */

	/* Se libera el bloque: */
	bl->used = 0;
}

