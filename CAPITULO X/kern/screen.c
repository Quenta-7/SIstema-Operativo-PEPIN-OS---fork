#include "types.h"
#include "io.h"

#define __SCREEN__
#include "screen.h"


/* 
 * scrollup — Desplaza la pantalla de texto VGA hacia arriba n líneas.
 * Rellena las líneas inferiores con espacios vacíos (fondo negro, texto gris).
 * Parámetro:
 *   n: Número de líneas a desplazar hacia arriba.
 */
void scrollup(unsigned int n)
{
	unsigned char *video, *tmp;

	/* Recorre cada celda de la memoria de pantalla (mapeada a partir de RAMSCREEN) */
	for (video = (unsigned char *) RAMSCREEN;
	     video < (unsigned char *) SCREENLIM; video += 2) {
		tmp = (unsigned char *) (video + n * 160); /* 160 bytes por fila (80 columnas * 2 bytes/celda) */

		if (tmp < (unsigned char *) SCREENLIM) {
			*video = *tmp;              /* Copia el carácter */
			*(video + 1) = *(tmp + 1);  /* Copia el atributo de color */
		} else {
			*video = 0;                 /* Rellena con espacio en blanco */
			*(video + 1) = 0x07;        /* Atributo gris sobre fondo negro */
		}
	}

	kY -= n; /* Ajusta la posición de la coordenada Y del cursor */
	if (kY < 0)
		kY = 0;
}

/*
 * putcar — Escribe un carácter en la posición actual de la pantalla
 * y actualiza la posición del cursor de texto (coordenadas kX, kY).
 */
void putcar(uchar c)
{
	unsigned char *video;

	if (c == 10) {		/* CR-NL: Salto de línea (10) */
		kX = 0;
		kY++;
	} else if (c == 9) {	/* TAB: Tabulación (9), avanza a la siguiente columna múltiplo de 8 */
		kX = kX + 8 - (kX % 8);
	} else if (c == 13) {	/* CR: Retorno de carro (13) */
		kX = 0;
	} else {		/* Escribe el carácter en la memoria de pantalla */
		video = (unsigned char *) (RAMSCREEN + 2 * kX + 160 * kY);
		*video = c;             /* Escribe el byte del carácter */
		*(video + 1) = kattr;   /* Escribe el byte de atributo de color */

		kX++; /* Avanza a la siguiente columna */
		if (kX > 79) {
			kX = 0;
			kY++;
		}
	}

	/* Si el cursor excede la última línea (24), desplaza la pantalla */
	if (kY > 24)
		scrollup(kY - 24);
}

/*
 * print — Imprime una cadena de caracteres finalizada en '\0' (nulo)
 * en la posición actual del cursor.
 */
void print(char *string)
{
	while (*string != 0) {	/* Recorre la cadena hasta encontrar el terminador nulo */
		putcar(*string);
		string++;
	}
}

/*
 * dump — Muestra el valor en hexadecimal de n bytes desde una dirección indicada.
 * Útil para tareas de depuración en pantalla.
 */
void dump(uchar* addr, int n)
{
	char c1, c2;
	char *tab = "0123456789ABCDEF";

	while(n--) {
		c1 = tab[(*addr & 0xF0)>>4]; /* Obtiene el nibble superior */
		c2 = tab[*addr & 0x0F];       /* Obtiene el nibble inferior */
		addr++;
		putcar(c1);
		putcar(c2);
	}
}

/*
 * move_cursor — Mueve el cursor de texto de hardware VGA a las coordenadas x, y
 * controlando los registros del controlador VGA de pantalla CRT.
 */
void move_cursor(u8 x, u8 y)
{
	u16 c_pos;

	c_pos = y * 80 + x; /* Calcula la posición lineal (80 celdas por línea) */

	/* Registro 0x0F: Parte baja de la posición del cursor */
	outb(0x3d4, 0x0f);
	outb(0x3d5, (u8) c_pos);
	/* Registro 0x0E: Parte alta de la posición del cursor */
	outb(0x3d4, 0x0e);
	outb(0x3d5, (u8) (c_pos >> 8));
}

/*
 * show_cursor — Hace visible el cursor en las coordenadas actuales kX, kY
 */
void show_cursor(void)
{
	move_cursor(kX, kY);
}

/*
 * hide_cursor — Mueve el cursor de hardware fuera de la pantalla visible para ocultarlo
 */
void hide_cursor(void)
{
	move_cursor(-1, -1);
}

