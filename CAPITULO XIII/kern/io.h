/* io.h - Funciones y macros macro-ensamblador para la Entrada/Salida (I/O) de puertos */

/* Deshabilita las interrupciones de hardware en la CPU */
#define cli asm("cli"::)

/* Habilita las interrupciones de hardware en la CPU */
#define sti asm("sti"::)

/* Escribe un byte en el puerto de E/S especificado */
#define outb(port,value) \
	asm volatile ("outb %%al, %%dx" :: "d" (port), "a" (value));

/* Escribe un byte en el puerto de E/S especificado e introduce una breve pausa de temporización */
#define outbp(port,value) \
	asm volatile ("outb %%al, %%dx; jmp 1f; 1:" :: "d" (port), "a" (value));

/* Lee un byte desde el puerto de E/S especificado */
#define inb(port) ({    \
	unsigned char _v;       \
	asm volatile ("inb %%dx, %%al" : "=a" (_v) : "d" (port)); \
        _v;     \
})
