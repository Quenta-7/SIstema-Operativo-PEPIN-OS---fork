/* sys_sbrk.c — sys_sbrk(size): amplía el "heap" (montón) del proceso actual.
 * Simplemente adelanta el tope del heap e_heap en 'size' bytes y devuelve el
 * valor anterior (la dirección donde empieza el nuevo espacio): el clásico
 * mecanismo de Unix "brk/sbrk". La memoria física se añade bajo demanda
 * cuando el proceso se en cuanto a esas direcciones (demand paging). */
#include "process.h"

char* sys_sbrk(int size)
{
	char *ret;			/* la cima ANTIGUA del heap (a devolver). */
	ret = current->e_heap;		/* `ret` apunta al comienzo del bloque nuevo. */

	current->e_heap += size;	/* y el tope del heap se adelanta 'size'. */
	return ret;
}