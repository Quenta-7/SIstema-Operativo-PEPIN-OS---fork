/* io.h — Entrada/salida de bajo nivel contra los puertos de E/S del i386.
   El procesador se comunica con los periféricos (PIC, teclado, disco IDE,
   etc.) mediante puertos numerados, accedidos con las instrucciones in/out.
   Todas estas macros son pequeñas envolturas de asm en línea de GCC. */

#include "types.h"              /* u8/u16/u32 ya definidos. */

/* desactive les interruptions */
#define cli asm("cli"::)          /* cli = Clear Interrupt Flag: DESactiva las
                                     interrupciones (IF=0) a nivel de CPU. */

/* reactive les interruptions */
#define sti asm("sti"::)          /* sti = Set Interrupt Flag: REACTiva las
                                     interrupciones (IF=1) a nivel de CPU. */

/* ecrit un octet sur un port */
#define outb(port,value) \
	asm volatile ("outb %%al, %%dx" :: "d" (port), "a" (value));
	/* Escribe un BYTE (8 bits) en el puerto indicado.
	   "a"(value): el dato se mete en AL. "d"(port): el nº de puerto en DX.
	   volatile: no se le puede mover/desechar la instrucción. */

/* ecrit un octet sur un port et marque une temporisation  */
#define outbp(port,value) \
	asm volatile ("outb %%al, %%dx; jmp 1f; 1:" :: "d" (port), "a" (value));
	/* outb + pequeña pausa ("jmp a la siguiente línea") para darle tiempo
	   a periféricos lentos (p. ej. el teclado/8259) antes del siguiente acceso. */

/* lit un octet sur un port */
#define inb(port) ({    \
	unsigned char _v;       \
	asm volatile ("inb %%dx, %%al" : "=a" (_v) : "d" (port)); \
        _v;     \
})
	/* Lee UN byte del puerto y lo devuelve.
	   "=a"(_v): el resultado leído a AL se guarda en _v. */

/* ecrit un mot de 16 bits sur un port */
#define outw(port,value) \
	asm volatile ("outw %%ax, %%dx" :: "d" (port), "a" (value));
	/* Igual que outb pero transfiere un MÓ de 16 bits (AX). */

/* lit un mot de 16 bits sur un port */
#define inw(port) ({		\
	u16 _v;			\
	asm volatile ("inw %%dx, %%ax" : "=a" (_v) : "d" (port));	\
        _v;			\
})
	/* Lee un MÓ de 16 bits (AX) del puerto y lo devuelve. */