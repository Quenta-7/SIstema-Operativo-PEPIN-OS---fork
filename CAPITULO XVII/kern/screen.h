#include "types.h"

#ifdef __SCREEN__

#define RAMSCREEN 0xB8000	/* Dirección de inicio de la memoria de video de texto VGA */
#define SIZESCREEN 0xFA0	/* 4000 bytes (80 cols * 25 filas * 2 bytes por carácter) */
#define SCREENLIM 0xB8FA0       /* Límite superior de la memoria de video */

char kX = 0;			/* Posición X actual (columna) del cursor */
char kY = 8;                    /* Posición Y actual (fila) del cursor */
char kattr = 0x07;		/* Atributo de color por defecto (blanco sobre negro) */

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

