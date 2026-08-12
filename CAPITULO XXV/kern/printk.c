/* printk.c — "printf" del núcleo. Como no tenemos libc, printk() es capaz de
   mostrar strings en pantalla con formato básico (%d, %u, %x, %p, %s) y un
   ancho opcional de dígitos. El resto del capítulo la usará para los mensajes
   de arranque y de depuración. */

#include <stdarg.h>		/* funciones va_start/va_arg para argumentos variables. */
#include "screen.h"		/* para usar putcar() (escritura de caracteres). */
#include "lib.h"		/* strlen() y itoa() que usaremos abajo. */

/* printk(): imprime la cadena de formato 's' sustituyendo los %... forms. */
void printk(char *s, ...)
{
	va_list ap;			/* "á" de : puntero a los argumentos variables. */

	char buf[16];			/* buffer local para el texto de un entero convertido. */
	int i, j, size, buflen, neg;	/* auxiliares: índices, ancho, longitudes, signo. */

	unsigned char c;		/* carácter actual de la cadena de formato. */
	int ival;			/* entero con signo (para %d). */
	unsigned int uival;		/* entero sin signo (para %u, %x...). */

	va_start(ap, s);		/* inicializa el puntero de argumentos tras s. */

	while ((c = *s++)) {	/* recorre la cadena carácter a carácter. */
		size = 0;		/* ancho pedido (p. ej. %03d -> 3). */
		neg = 0;		/* bandera de número negativo. */

		if (c == 0)		/* fin de cadena: */
			break;		/* salimos del bucle. */
		else if (c == '%') {	/* encontramos un especificador de formato: */
			c = *s++;	/* leemos el carácter que identifica el tipo. */
			if (c >= '0' && c <= '9') {	/* primer carácter dígito = ancho: */
				size = c - '0';	/* lo guardamos como ancho mínimo. */
				c = *s++;	/* leemos el carácter real del tipo. */
			}

			if (c == 'd') {		/* entero decimal con signo: */
				ival = va_arg(ap, int);	/* tomamos el argumento. */
				if (ival < 0) {		/* si es negativo... */
					uival = 0 - ival;	/* convertimos a valor absoluto... */
					neg++;			/* ...y lo recordamos. */
				} else			/* si no... */
					uival = ival;	/* usamos el valor tal cual. */
				itoa(buf, uival, 10);	/* convertimos a base 10. */

				buflen = strlen(buf);	/* longitud del texto generado. */
				if (buflen < size)	/* si pedimos más ancho del que hay... */
					for (i = size, j = buflen; i >= 0; i--, j--)
						buf[i] = (j >= 0) ? buf[j] : '0';
				/* ...desplaza los dígitos a la derecha y rellena
				 * espacios a la izquierda con '0' (ancho mínimo). */

				if (neg)		/* si era negativo: */
					printk("-%s", buf);	/* precedemos un '-'. */
				else			/* sino... */
					printk(buf);		/* imprimimos el buffer. */
			} else if (c == 'u') {	/* %u: entero decimal SIN signo. */
				uival = va_arg(ap, int);	/* tomamos el argumento. */
				itoa(buf, uival, 10);	/* convertimos a base 10. */

				buflen = strlen(buf);	/* longitud del texto generado. */
				if (buflen < size)	/* si el ancho pedido es mayor... */
					for (i = size, j = buflen; i >= 0;
					     i--, j--)
						buf[i] =	/* rellena a la izquierda con '0' */
						    (j >=
						     0) ? buf[j] : '0';

				printk(buf);	/* imprimimos el resultado. */
			} else if (c == 'x' || c == 'X') {	/* %x: hexadecimal. */
				uival = va_arg(ap, int);	/* argumento sin signo. */
				itoa(buf, uival, 16);	/* conversión a base 16. */

				buflen = strlen(buf);	/* longitud. */
				if (buflen < size)	/* ancho mínimo igual que antes. */
					for (i = size, j = buflen; i >= 0; i--)
						buf[i] = (j >= 0) ? buf[j] : '0';

				printk("0x%s", buf);	/* precedido de "0x". */
			} else if (c == 'p') {	/* %p: puntero (hex de 8 dígitos). */
				uival = va_arg(ap, int);	/* argumento (dirección). */
				itoa(buf, uival, 16);	/* a hexadecimal. */
				size = 8;		/* forzar ancho de 8 dígitos. */

				buflen = strlen(buf);	/* longitud actual. */
				if (buflen < size)	/* ancho mínimo */
					for (i = size, j = buflen; i >= 0; i--)
						buf[i] = (j >= 0) ? buf[j] : '0';

				printk("0x%s", buf);	/* imprime dirección. */
			} else if (c == 's') {	/* %s: cadena de caracteres. */
				printk((char *) va_arg(ap, int));	/* imprime recursivamente el string. */
			} 
		} else			/* no es un % ni la cadena terminó... */
			putcar(c);	/* ...imprime el carácter directamente. */
	}

	return;			/* fin de printk. */
}