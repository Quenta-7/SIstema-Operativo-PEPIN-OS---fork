/* screen.h - Cabecera para el controlador de pantalla de texto VGA */

#include "types.h"

#ifdef __SCREEN__

#define RAMSCREEN 0xB8000	/* Dirección física de inicio de la memoria de video VGA */
#define SIZESCREEN 0xFA0	/* 4000 bytes (80x25 caracteres * 2 bytes por celda) */
#define SCREENLIM 0xB8FA0

char kX = 0;			/* Posición X actual del cursor */
char kY = 8;            /* Posición Y actual del cursor */
char kattr = 0x07;		/* Atributos de color por defecto (gris sobre negro) */

#else

extern char kX;
extern char kY;
extern char kattr;

#endif				/* __SCREEN__ */

void scrollup(unsigned int);
void putcar(uchar);
void dump(uchar*, int);
void move_cursor(u8, u8);
void show_cursor(void);
void hide_cursor(void);
