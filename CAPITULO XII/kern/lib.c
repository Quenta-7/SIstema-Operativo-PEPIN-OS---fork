/* lib.c - Funciones auxiliares genéricas del kernel */

/*
 * memcpy — Copia 'n' bytes de la dirección lineal 'src' a la dirección lineal 'dst'.
 */
void *memcpy(char *dst, char *src, int n)
{
	char *p = dst;
	while (n--)
		*dst++ = *src++;
	return p;
}
