/* types.h — Tipos base del núcleo, definidos una sola vez.
   Cada capítulo del tutorial (II a XXIV) reutiliza enteros sin signo de
   tamaño fijo, imprescindibles para manipular registros, descriptores y
   estructuras de bajo nivel que tienen un ancho exacto en memoria. */

#ifndef _I386_TYPE_               /* Si la macro no está definida todavía... */
#define _I386_TYPE_              /* ...se define. Con esto evitamos que el
                                    contenido se incluya dos veces (guard de
                                    doble inclusión) cuando varios .c
                                    incluyen este archivo. */

typedef unsigned char u8;       /* u8  = entero de 8  bits SIN signo. */
typedef unsigned short u16;     /* u16 = entero de 16 bits SIN signo. */
typedef unsigned int u32;       /* u32 = entero de 32 bits SIN signo
                                   (es el tamaño de un registro i386). */
typedef unsigned char uchar;    /* uchar = alias legible de "unsigned char". */

#endif                          /* Fin de la guardia de inclusión. */