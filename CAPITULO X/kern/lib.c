/*
 * memcpy — Copia un bloque de memoria de un origen a un destino.
 * Parámetros:
 *   dst: Puntero a la dirección de memoria de destino.
 *   src: Puntero a la dirección de memoria de origen.
 *   n:   Número de bytes a copiar.
 */
void *memcpy(char *dst, char *src, int n)
{
	char *p = dst;  /* Guarda la dirección de inicio del destino */
	while (n--)     /* Bucle para copiar cada byte */
		*dst++ = *src++;
	return p;       /* Retorna el puntero inicial de destino */
}

