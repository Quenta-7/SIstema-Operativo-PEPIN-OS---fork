/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/printk.c
 * Descripción: Función de formateo e impresión del kernel (printk).
 *              Soporta especificadores de formato (%d, %u, %x, %p, %s).
 * ==============================================================================
 */

#include <stdarg.h>
#include "screen.h"
#include "lib.h"

/*
 * Imprime cadenas formateadas en la pantalla VGA a través de putcar().
 * Acepta argumentos variables según los modificadores de tipo especificados.
 */
void printk(char *s, ...)
{
	va_list ap;

	char buf[16];
	int i, j, size, buflen, neg;

	unsigned char c;
	int ival;
	unsigned int uival;

	/* Iniciar procesamiento de la lista de argumentos variables */
	va_start(ap, s);

	while ((c = *s++)) {
		size = 0;
		neg = 0;

		if (c == 0)
			break;
		else if (c == '%') {
			c = *s++;
			/* Determinar si se especifica un ancho de campo numérico */
			if (c >= '0' && c <= '9') {
				size = c - '0';
				c = *s++;
			}

			if (c == 'd') {
				/* Entero con signo (base 10) */
				ival = va_arg(ap, int);
				if (ival < 0) {
					uival = 0 - ival;
					neg++;
				} else
					uival = ival;
				itoa(buf, uival, 10);

				buflen = strlen(buf);
				if (buflen < size)
					for (i = size, j = buflen; i >= 0;
					     i--, j--)
						buf[i] =
						    (j >=
						     0) ? buf[j] : '0';

				if (neg)
					printk("-%s", buf);
				else
					printk(buf);
			} else if (c == 'u') {
				/* Entero sin signo (base 10) */
				uival = va_arg(ap, int);
				itoa(buf, uival, 10);

				buflen = strlen(buf);
				if (buflen < size)
					for (i = size, j = buflen; i >= 0;
					     i--, j--)
						buf[i] =
						    (j >=
						     0) ? buf[j] : '0';

				printk(buf);
			} else if (c == 'x' || c == 'X') {
				/* Valor hexadecimal (base 16) */
				uival = va_arg(ap, int);
				itoa(buf, uival, 16);

				buflen = strlen(buf);
				if (buflen < size)
					for (i = size, j = buflen; i >= 0;
					     i--, j--)
						buf[i] =
						    (j >=
						     0) ? buf[j] : '0';

				printk("0x%s", buf);
			} else if (c == 'p') {
				/* Puntero de memoria en hexadecimal (8 dígitos) */
				uival = va_arg(ap, int);
				itoa(buf, uival, 16);
				size = 8;

				buflen = strlen(buf);
				if (buflen < size)
					for (i = size, j = buflen; i >= 0;
					     i--, j--)
						buf[i] =
						    (j >=
						     0) ? buf[j] : '0';

				printk("0x%s", buf);
			} else if (c == 's') {
				/* Cadena de texto */
				printk((char *) va_arg(ap, int));
			} 
		} else
			putcar(c);
	}

	return;
}
