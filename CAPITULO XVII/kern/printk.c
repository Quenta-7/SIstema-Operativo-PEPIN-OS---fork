#include <stdarg.h>
#include "screen.h"
#include "lib.h"

/*
 * printk — Función de impresión formateada simple para el kernel (similar a printf).
 * Soporta especificadores básicos: %d (entero con signo), %u (sin signo),
 * %x/%X (hexadecimal), %p (puntero de 32 bits formateado con ceros a la izquierda) y %s (cadenas).
 */
void printk(char *s, ...)
{
	va_list ap;

	char buf[16];
	int i, j, size, buflen, neg;

	unsigned char c;
	int ival;
	unsigned int uival;

	va_start(ap, s); /* Inicializar lista de argumentos variables */

	while ((c = *s++)) {
		size = 0;
		neg = 0;

		if (c == 0)
			break;
		else if (c == '%') {
			c = *s++;
			/* Detectar ancho mínimo si hay dígitos después de '%' */
			if (c >= '0' && c <= '9') {
				size = c - '0';
				c = *s++;
			}

			/* %d : Entero con signo */
			if (c == 'd') {
				ival = va_arg(ap, int);
				if (ival < 0) {
					uival = 0 - ival;
					neg++;
				} else
					uival = ival;
				itoa(buf, uival, 10);

				/* Ajustar relleno con ceros a la izquierda si el tamaño es menor que el especificado */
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
			} 
			/* %u : Entero sin signo */
			else if (c == 'u') {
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
			} 
			/* %x o %X : Representación hexadecimal */
			else if (c == 'x' || c == 'X') {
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
			} 
			/* %p : Puntero (hexadecimal formateado a 8 dígitos) */
			else if (c == 'p') {
				uival = va_arg(ap, int);
				itoa(buf, uival, 16);
				size = 8; /* Forzar ancho de 8 caracteres */

				buflen = strlen(buf);
				if (buflen < size)
					for (i = size, j = buflen; i >= 0;
					     i--, j--)
						buf[i] =
						    (j >=
						     0) ? buf[j] : '0';

				printk("0x%s", buf);
			} 
			/* %s : Cadena de caracteres */
			else if (c == 's') {
				printk((char *) va_arg(ap, int));
			} 
		} else
			putcar(c); /* Escribir un carácter plano */
	}

	return;
}
