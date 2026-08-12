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
 * strlen — Devuelve la longitud de una cadena de caracteres terminada en nulo.
 */
int strlen(char *s)
{
	int i = 0;
	while (*s++)
		i++;
	return i;
}

/*
 * itoa — Convierte un entero sin signo 'n' a su representación en caracteres ASCII
 * utilizando la base numérica provista (ej. 10 para decimal, 16 para hexadecimal).
 */
void itoa(char *buf, unsigned long int n, int base)
{
	unsigned long int tmp;
	int i, j;

	tmp = n;
	i = 0;

	do {
		tmp = n % base;
		buf[i++] = (tmp < 10) ? (tmp + '0') : (tmp + 'a' - 10);
	} while (n /= base);
	buf[i--] = 0;

	/* Invertir el búfer para obtener el orden correcto de los dígitos */
	for (j = 0; j < i; j++, i--) {
		tmp = buf[j];
		buf[j] = buf[i];
		buf[i] = tmp;
	}
}
