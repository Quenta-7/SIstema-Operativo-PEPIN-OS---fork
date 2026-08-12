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
 * putcar — Escribe un carácter en la posición actual de la pantalla
 * y actualiza la posición del cursor de texto (coordenadas kX, kY).
 */
void putcar(uchar c)
{
	unsigned char *video;

	if (c == 10) {		/* CR-NL: Salto de línea */
		kX = 0;
		kY++;
	} else if (c == 9) {	/* TAB: Tabulación */
		kX = kX + 8 - (kX % 8);
	} else if (c == 13) {	/* CR: Retorno de carro */
		kX = 0;
	} else {		/* Otros caracteres imprimibles */
		video = (unsigned char *) (RAMSCREEN + 2 * kX + 160 * kY);
		*video = c;
		*(video + 1) = kattr;

		kX++;
		if (kX > 79) {
			kX = 0;
			kY++;
		}
	}

	if (kY > 24)
		scrollup(kY - 24);
}

/*
 * dump — Muestra el valor en hexadecimal de n bytes desde una dirección indicada.
 */
void dump(uchar* addr, int n)
{
	char c1, c2;
	char *tab = "0123456789ABCDEF";

	while(n--) {
		c1 = tab[(*addr & 0xF0)>>4];
		c2 = tab[*addr & 0x0F];
		addr++;
		putcar(c1);
		putcar(c2);
	}
}

/*
 * move_cursor — Mueve el cursor de texto de hardware VGA a las coordenadas x, y.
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

/*
 * show_cursor — Hace visible el cursor en las coordenadas actuales kX, kY.
 */
void show_cursor(void)
{
	move_cursor(kX, kY);
}

/*
 * hide_cursor — Mueve el cursor de hardware fuera de la pantalla visible para ocultarlo.
 */
void hide_cursor(void)
{
	move_cursor(-1, -1);
}
