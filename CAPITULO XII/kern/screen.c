#include "types.h"
#include "io.h"

#define __SCREEN__
#include "screen.h"


/* 
 * scrollup — Desplaza la pantalla de texto VGA (consola) hacia arriba
 * un número 'n' de líneas (normalmente de 0 a 25).
 */
void scrollup(unsigned int n)
{
	unsigned char *video, *tmp;

	/* Recorrer la memoria de video de texto (RAMSCREEN = 0xB8000) */
	for (video = (unsigned char *) RAMSCREEN;
	     video < (unsigned char *) SCREENLIM; video += 2) {
		tmp = (unsigned char *) (video + n * 160); /* 160 bytes por fila (80 columnas * 2 bytes/carácter) */

		/* Mover el carácter de la línea inferior a la superior */
		if (tmp < (unsigned char *) SCREENLIM) {
			*video = *tmp;
			*(video + 1) = *(tmp + 1);
		} else {
			/* Limpiar la última fila recién creada escribiendo espacios vacíos con el atributo estándar */
			*video = 0;
			*(video + 1) = 0x07;
		}
	}

	/* Ajustar la coordenada Y del cursor */
	kY -= n;
	if (kY < 0)
		kY = 0;
}

/*
 * putcar — Escribe un carácter individual en la pantalla y actualiza las coordenadas de escritura.
 */
void putcar(uchar c)
{
	unsigned char *video;

	if (c == 10) {		/* Retorno de carro + Salto de línea (LF) */
		kX = 0;
		kY++;
	} else if (c == 9) {	/* Tabulador */
		kX = kX + 8 - (kX % 8);
	} else if (c == 13) {	/* Retorno de carro (CR) */
		kX = 0;
	} else {		/* Caracteres alfanuméricos imprimibles */
		video = (unsigned char *) (RAMSCREEN + 2 * kX + 160 * kY);
		*video = c;            /* Código ASCII */
		*(video + 1) = kattr;  /* Atributo de color */

		kX++;
		if (kX > 79) {
			kX = 0;
			kY++;
		}
	}

	/* Hacer scroll hacia arriba si el cursor supera el límite de filas (24) */
	if (kY > 24)
		scrollup(kY - 24);
}

/*
 * print — Muestra en pantalla una cadena de caracteres terminada en nulo a partir de la posición actual del cursor.
 */
void print(char *string)
{
	while (*string != 0) {
		putcar(*string);
		string++;
	}
}

/*
 * dump — Muestra el valor en formato hexadecimal de 'n' bytes desde la dirección especificada.
 */
void dump(uchar* addr, int n)
{
	char c1, c2;
	char *tab = "0123456789ABCDEF";

	while(n--) {
		c1 = tab[(*addr & 0xF0)>>4]; /* Dígito hexadecimal alto */
		c2 = tab[*addr & 0x0F];       /* Dígito hexadecimal bajo */
		addr++;
		putcar(c1);
		putcar(c2);
	}
}

/*
 * move_cursor — Configura físicamente la posición del cursor de pantalla interactuando con los puertos del controlador VGA CRT.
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
 * show_cursor — Hace visible el cursor físico colocándolo en las coordenadas actuales de escritura del kernel.
 */
void show_cursor(void)
{
	move_cursor(kX, kY);
}

/*
 * hide_cursor — Oculta el cursor físico desplazándolo fuera del rango visible de la pantalla.
 */
void hide_cursor(void)
{
	move_cursor(-1, -1);
}
