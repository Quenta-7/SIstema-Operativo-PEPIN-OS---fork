/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/screen.h
 * Descripción: Funciones y variables globales para la manipulación directa de la
 *              memoria de video VGA en modo texto (0xB8000).
 * ==============================================================================
 */

#ifndef __SCREEN_H__
#define __SCREEN_H__

#include "io.h"
#include "types.h"

#ifdef __SCREEN__

#define RAMSCREEN  0xB8000	/* Dirección base de la memoria de video VGA modo texto */
#define SIZESCREEN 0xFA0	/* 4000 bytes (80 columnas x 25 filas x 2 bytes/carácter) */
#define SCREENLIM  0xB8FA0      /* Dirección límite de la pantalla */

char kX = 0;			/* Columna actual del cursor (0 a 79) */
char kY = 8;                    /* Fila actual del cursor (0 a 24) */
char kattr = 0x07;		/* Atributo de color por defecto (gris claro sobre fondo negro) */

#else

extern char kX;
extern char kY;
extern char kattr;

#endif				/* __SCREEN__ */

/* Desplaza el contenido de la pantalla hacia arriba 'n' líneas */
void scrollup(unsigned int n);

/* Escribe un carácter ASCII en la posición actual del cursor */
void putcar(uchar c);

/* Mueve el cursor del controlador VGA a las coordenadas (x, y) */
void move_cursor(u8 x, u8 y);

/* Muestra el cursor de hardware en la pantalla */
void show_cursor(void);

/* Oculta el cursor de hardware enviándolo fuera del área visible */
void hide_cursor(void);

#endif /* __SCREEN_H__ */
