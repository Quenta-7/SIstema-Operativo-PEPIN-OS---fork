/* screen.h — Definiciones y variables para escribir texto en pantalla.
   Pépin escribe directamente sobre la memoria de video en modo texto
   (0xB8000), lo cual es más rápido que pedírselo al firmware. */

#include "io.h"                  /* Para usar el cursor hardware (ports 0x3D4...). */
#include "types.h"               /* u8/u16/u32. */

#ifdef __SCREEN__                /* Si este .h se incluye del .c que define
                                    las variables de pantalla (screen.c)... */

#define RAMSCREEN 0xB8000        /* Dirección de inicio de la memoria de video en modo texto. */
#define SIZESCREEN 0xFA0         /* 4000 = 80 chars x 25 filas x 2 bytes (car+atribut). */
#define SCREENLIM 0xB8FA0        /* Fin de la memoria de video (0xB8000+4000). */

char kX = 0;                     /* Columna actual usada por el modo del núcleo. */
char kY = 8;                     /* Fila actual. */
char kattr = 0x07;               /* Atributo por defecto: gris claro sobre negro. */

char cursorX = 0;                /* Coordenada X del cursor del shell. */
char cursorY = 8;
char cursorA = 0x40;             /* Atributo del cursor (a veces bloque inverso). */
char cursorC = ' ';              /* Carácter que dibuja el cursor. */

#else

extern char kX;                  /* Declaración extern para el resto de archivos. */
extern char kY;
extern char kattr;
extern char cursorX;
extern char cursorY;
extern char cursorA;
extern char cursorC;

#endif				/* __SCREEN__ */

void scrollup(unsigned int);     /* Desplaza el texto hacia arriba un nº de líneas. */
void putcar(uchar);              /* Escribe un carácter en pantalla en e geto. */
void move_hw_cursor(u8, u8);     /* Mueve el cursor hardware del CRT (ports 0x3D4/0x3D5). */
void hide_hw_cursor(void);       /* Oculta el cursor hardware. */
void show_cursor(void);          /* Muestra el cursor del shell por software. */
void hide_cursor(void);          /* Oculta el cursor del shell por software. */