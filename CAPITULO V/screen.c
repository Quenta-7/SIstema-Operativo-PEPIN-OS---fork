#include "types.h"

#define RAMSCREEN 0xB8000	/* Inicio de la memoria de video */
#define SIZESCREEN 0xFA0	/* 4000, número de bytes de una página de texto */
#define SCREENLIM 0xB8FA0

char kX = 0;			/* Posición actual del cursor en la pantalla (X) */
char kY = 17;           /* Posición actual del cursor en la pantalla (Y) */
char kattr = 0x0E;		/* CAMBIO DE COLOR: Atributos de video (0x0E es amarillo sobre negro) */


/* 
 * 'scrollup' desplaza la pantalla (la consola mapeada en RAM) hacia arriba
 * n líneas (de 0 a 25).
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
			*(video + 1) = 0x07; /* Rellena con espacio gris sobre negro */
		}
	}

	kY -= n;
	if (kY < 0)
		kY = 0;
}

void putcar(uchar c)
{
	unsigned char *video;
	int i;

	if (c == 10) {		/* CR-NL (Nueva línea) */
		kX = 0;
		kY++;
	} else if (c == 9) {	/* TAB (Tabulación) */
		kX = kX + 8 - (kX % 8);
	} else if (c == 13) {	/* CR (Retorno de carro) */
		kX = 0;
	} else {		/* Otros caracteres */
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
 * 'print' muestra en pantalla, en la posición actual del cursor, una cadena
 * de caracteres terminada por \0.
 */
void print(char *string)
{
	while (*string != 0) {	/* Mientras el carácter sea diferente de 0x0 */
		putcar(*string);
		string++;
	}
}
