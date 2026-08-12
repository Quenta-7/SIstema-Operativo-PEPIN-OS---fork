#include "types.h"

#ifdef __SCREEN__

#define RAMSCREEN 0xB8000	/* Inicio de la memoria de video */
#define SIZESCREEN 0xFA0	/* 4000, número de bytes de una página de texto */
#define SCREENLIM 0xB8FA0

char kX = 0;			/* Posición actual del cursor en la pantalla (X) */
char kY = 8;            /* Posición actual del cursor en la pantalla (Y) */
char kattr = 0x07;		/* CAMBIO DE COLOR: Atributos de video (0x07 es gris sobre negro) */

#else

extern char kX;
extern char kY;
extern char kattr;

#endif				/* __SCREEN__ */

void scrollup(unsigned int);
void putcar(uchar);
void print(char*);
