/* screen.c — Pintaclavijas de texto sobre la memoria de vídeo (modo texto).
   El núcleo escribe directamente en 0xB8000 (memoria de vídeo). Cada carácter
   se representa con 2 bytes: el carácter y su atributo (color). */

#include "io.h"
#include "types.h"

#define __SCREEN__			/* Activa la rama __SCREEN__ de screen.h: declara
					   aquí las variables globales de pantalla de
					   manera que queden definidas una sola vez. */
#include "screen.h"

/*
 * scrollup(): desplaza el contenido de la pantalla 'n' líneas hacia arriba.
 * Permite mostrar texto cuando el cursor llega a la última fila.
 */
void scrollup(unsigned int n)
{
	unsigned char *video, *tmp;

	/* Recorremos todas las posiciones de la pantalla, de 2 en 2 bytes
	 * (el primer byte es el carácter y el segundo su atributo). */
	for (video = (unsigned char *) RAMSCREEN;
	     video < (unsigned char *) SCREENLIM; video += 2) {
		/* Dirección de la posición situada 'n' filas más abajo.
		 * Cada fila ocupa 80 chars*2 = 160 bytes, de ahí el factor 160. */
		tmp = (unsigned char *) (video + n * 160);

		if (tmp < (unsigned char *) SCREENLIM) { /* Aún dentro de la pantalla: */
			*video = *tmp;		/* ...copiamos el carácter de abajo... */
			*(video + 1) = *(tmp + 1);	/* ...y su atributo. */
		} else {		/* Fuera de la pantalla (abajo): */
			*video = 0;		/* rellenamos con carácter nulo... */
			*(video + 1) = 0x07;	/* ...y color gris claro sobre negro. */
		}
	}

	kY -= n;			/* El cursor sube 'n' filas para seguir la vista. */
	if (kY < 0)			/* Evitamos que quede por encima. */
		kY = 0;
}

/*
 * putcar(): escribe un carácter 'c' en la posición (kX, kY) y gestiona
 * los caracteres de control (salto de línea, backspace, tabulador, retorno).
 */
void putcar(uchar c)
{
	unsigned char *video;

	hide_cursor();			/* Ocultar el cursor software mientras pintamos. */
	video = (unsigned char *) (RAMSCREEN + 2 * kX + 160 * kY);	/* Dirección a dibujar. */

	if (c == 10) {		/* CR-NL (salto de línea) */
		kX = 0;			/* vuelve a la columna 0... */
		kY++;			/* ...y bajauna fila. */
	} else if (c == 8) {	/* BS (backspace) */
		if (kX) {			/* Si hay columna previa... */
			*(video + 1) = 0x0;	/* ...borra la celda (atributo nulo)... */
			kX--;			/* ...y retrocede el cursor. */
		}
	} else if (c == 9) {	/* TAB */
		kX = kX + 8 - (kX % 8);		/* avanza a la siguiente tabulación (múltiplo de 8). */
	} else if (c == 13) {	/* CR (retorno de carro) */
		kX = 0;			/* columna a la izquierda sin cambiar de fila. */
	} else {		/* autres caracteres */	/* resto de caracteres imprimibles: */
		*video = c;			/* escribimos el carácter... */
		*(video + 1) = kattr;	/* ... y su atributo. */

		kX++;			/* avanzamos el cursor; */
		if (kX > 79) {		/* si se pasa de la última columna (índice 79): */
			kX = 0;		/* reesecar la columna */
			kY++;		/* y bajar la siguiente fila. */
		}
	}

	if (kY > 24)			/* si pasamos de la última fila visible... */
		scrollup(kY - 24);	/* ...desplaza la pantalla para dejar sitio. */

	show_cursor();			/* redibuja el cursor en su nueva posición. */
}

/*
 * move_hw_cursor(): posiciona el cursor REAL del hardware de vídeo.
 * Se usa escribiendo en los puertos 0x3D4 (índice) y 0x3D5 (dato). */
void move_hw_cursor(u8 x, u8 y)
{
	u16 c_pos;

	c_pos = y * 80 + x;		/* Índice lineal de la posición (fila*80 + col). */

	outb(0x3d4, 0x0f);		/* seleccionar registro bajo del cursor (0x0f). */
	outb(0x3d5, (u8) c_pos);	/* escribir la parte baja de la posición. */
	outb(0x3d4, 0x0e);		/* seleccionar registro alto (0x0e). */
	outb(0x3d5, (u8) (c_pos >> 8));	/* escribir la parte alta. */
}

/* hide_hw_cursor(): oculta el cursor hardware moviéndolo fuera de pantalla. */
void hide_hw_cursor(void)
{
	move_hw_cursor(-1, -1);		/* posición inválida => cursor invisible. */
}

/*
 * show_cursor(): dibuja por SOFTWARE el cursor en la posición (kX, kY)
 * escribiendo una celda llamativa sobre el texto.
 */
void show_cursor()
{
	unsigned char *video;

	cursorX = kX;			/* sincroniza las coords del cursor... */
	cursorY = kY;

	video = (unsigned char *) (RAMSCREEN + 2 * cursorX + 160 * cursorY);
	*video = cursorC;		/* escribe el carácter que hace de cursor... */
	*(video + 1) = cursorA;	/* ... con su atributo. */
}

/* hide_cursor(): borra el cursor dibujado por software. */
void hide_cursor(void)
{
	unsigned char *video;

	video = (unsigned char *) (RAMSCREEN + 2 * cursorX + 160 * cursorY);
	*(video + 1) = 0x0;		/* pone el atributo a nulo (no visible). */
}