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

/*
 * strlen — Retorna el tamaño en caracteres de una cadena terminada en nulo.
 */
int strlen(char *s)
{
	int i = 0;
	while (*s++)
		i++;
	return i;
}

/*
 * itoa — Convierte un número entero 'n' a su representación en caracteres
 * en un buffer, utilizando la base numérica dada (por ejemplo, 10 para decimal o 16 para hex).
 */
void itoa(char *buf, unsigned long int n, int base)
{
	unsigned long int tmp;
	int i, j;

	tmp = n;
	i = 0;

	/* Extraer cada dígito mediante divisiones sucesivas */
	do {
		tmp = n % base;
		buf[i++] = (tmp < 10) ? (tmp + '0') : (tmp + 'a' - 10);
	} while (n /= base);
	buf[i--] = 0; /* Añadir terminador nulo */

	/* Invertir la cadena obtenida en el buffer */
	for (j = 0; j < i; j++, i--) {
		tmp = buf[j];
		buf[j] = buf[i];
		buf[i] = tmp;
	}
}
