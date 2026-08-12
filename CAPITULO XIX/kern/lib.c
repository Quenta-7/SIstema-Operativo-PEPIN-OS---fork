/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/lib.c
 * Descripción: Implementación de funciones de biblioteca auxiliar para el kernel
 *              (memcpy, strcpy, strcmp, strlen, itoa).
 * ==============================================================================
 */

#include <stdarg.h>
#include "screen.h"

/*
 * Copia 'n' bytes desde la dirección 'src' hacia la dirección 'dst'.
 * Las direcciones deben ser válidas dentro del espacio lineal.
 */
void *memcpy(char *dst, char *src, int n)
{
	char *p = dst;
	while (n--)
		*dst++ = *src++;
	return p;
}

/*
 * Copia la cadena terminada en nulo 'src' en la dirección 'dst'.
 * Devuelve el número de caracteres copiados.
 */
int strcpy(char *dst, char *src)
{
	int i = 0;
	while ((dst[i] = src[i++]));

	return i;
}

/*
 * Compara dos cadenas 'dst' y 'src'.
 * Devuelve 0 si son idénticas, o 1 si difieren.
 */
int strcmp(char *dst, char *src)
{
	int i = 0;

	while ((dst[i] == src[i])) {
		if (src[i++] == 0)
			return 0;
	}

	return 1;
}

/*
 * Calcula y retorna la longitud en caracteres de la cadena 's' (excluyendo nulo).
 */
int strlen(char *s)
{
	int i = 0;
	while (*s++)
		i++;
	return i;
}

/*
 * Convierte un entero 'n' a su representación en cadena en el búfer 'buf'
 * según la base especificada (base 10 para decimal, base 16 para hexadecimal).
 */
void itoa(char *buf, unsigned long int n, int base)
{
	unsigned long int tmp;
	int i, j;

	tmp = n;
	i = 0;

	/* Extraer los dígitos del número en orden inverso */
	do {
		tmp = n % base;
		buf[i++] = (tmp < 10) ? (tmp + '0') : (tmp + 'a' - 10);
	} while (n /= base);
	buf[i--] = 0;

	/* Invertir la cadena para obtener la ordenación correcta */
	for (j = 0; j < i; j++, i--) {
		tmp = buf[j];
		buf[j] = buf[i];
		buf[i] = tmp;
	}
}
