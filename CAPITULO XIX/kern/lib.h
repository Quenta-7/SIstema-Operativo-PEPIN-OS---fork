/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/lib.h
 * Descripción: Funciones básicas de manipulación de cadenas, conversión e impresión
 *              de texto de la biblioteca estándar del kernel.
 * ==============================================================================
 */

#ifndef __LIB_H__
#define __LIB_H__

/* Copia 'len' bytes desde la dirección 'src' hacia la dirección 'dst' */
void *memcpy(void *dst, void *src, int len);

/* Copia la cadena 'src' en la cadena 'dst' */
int strcpy(char *dst, char *src);

/* Compara dos cadenas de caracteres lexicográficamente */
int strcmp(char *cs, char *ct);

/* Calcula y retorna la longitud de una cadena de caracteres */
int strlen(char *s);

/* Convierte un número entero a su representación en cadena de texto según la base dada */
void itoa(char *buf, long int value, int base);

/* Función de impresión con formato para el kernel (similar a printf) */
void printk(char *s, ...);

#endif /* __LIB_H__ */
