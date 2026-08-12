/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/screen.c
 * Descripción: Funciones para la manipulación de la pantalla en modo texto VGA
 *              (scrollup, putcar, control del cursor mediante puertos I/O 0x3D4/0x3D5).
 * ==============================================================================
 */

#include "io.h"
#include "types.h"

#define __SCREEN__
#include "screen.h"

/*
 * Desplaza la pantalla hacia arriba 'n' líneas y limpia las líneas inferiores.
 */
void scrollup(unsigned int n)
{
	unsigned char *video, *tmp;

	for (video = (unsigned char *) RAMSCREEN;
	     video < (unsigned char *) SCREENLIM; video += 2) {
		tmp = (unsigned char *) (video + n * 160);

		if (tmp < (unsigned char *) SCREENLIM) {
			*video = *tmp;
			*(video + 1) = *(tmp + 1);
		} else {
			*video = 0;
			*(video + 1) = 0x07;
		}
	}

	kY -= n;
	if (kY < 0)
		kY = 0;
}

/*
 * Escribe un carácter ASCII en la posición actual del cursor (kX, kY) con el
 * color de atributo 'kattr'. Maneja caracteres especiales (\n, \t, \r).
 */
void putcar(uchar c)
{
	unsigned char *video;

	if (c == 10) {		/* Nueva línea (\n) */
		kX = 0;
		kY++;
	} else if (c == 9) {	/* Tabulación (\t) */
		kX = kX + 8 - (kX % 8);
	} else if (c == 13) {	/* Retorno de carro (\r) */
		kX = 0;
	} else {		/* Caracteres imprimibles */
		video = (unsigned char *) (RAMSCREEN + 2 * kX + 160 * kY);
		*video = c;
		*(video + 1) = kattr;

		kX++;
		if (kX > 79) {
			kX = 0;
			kY++;
		}
	}

	/* Desplazar si se sobrepasa la última fila (24) */
	if (kY > 24)
		scrollup(kY - 24);
}

/*
 * Posiciona el cursor físico de hardware del adaptador VGA en (x, y).
 */
void move_cursor(u8 x, u8 y)
{
	u16 c_pos;

	c_pos = y * 80 + x;

	outb(0x3d4, 0x0f);
	outb(0x3d5, (u8) c_pos);
	outb(0x3d4, 0x0e);
	outb(0x3d5, (u8) (c_pos >> 8));
}

/* Muestra el cursor físico en la posición (kX, kY) */
void show_cursor(void)
{
	move_cursor(kX, kY);
}

/* Oculta el cursor físico desplazándolo fuera de la pantalla visible */
void hide_cursor(void)
{
	move_cursor(-1, -1);
}
