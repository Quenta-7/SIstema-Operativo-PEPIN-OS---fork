/* malloc.h — Mini asignador de memoria dinámica del USUARIO (el heap del
 * proceso). Cada bloque lleva una cabecera (malloc_header) con tamaño y flag
 * "usado". El heap lo amplía sys_sbrk(). La globals b_heap/e_heap se
 * materializan solo en malloc.c (con #define __MALLOC__). */

#define MALLOC_MINSIZE	16	/* tamaño mínimo de bloque. */
#define PAGESIZE	4096	/* bytes por página (coherente con el núcleo). */

struct malloc_header {		/* cabecera de cada bloque: */
	unsigned long size:31;	/* tamaño total del registro (bloque). */
	unsigned long used:1;	/* ¿está usado (1) o libre (0)? */
} __attribute__ ((packed));

#ifdef __MALLOC__		/* solo en malloc.c: */
	char *b_heap = 0;	/* punteros al inicio del heap... */
	char *e_heap = 0;		/* ...y a su "cima". */
#else				/* resto: externs. */
	extern char *b_heap;
	extern char *e_heap;
#endif

void* malloc (unsigned long);
void free(char *);