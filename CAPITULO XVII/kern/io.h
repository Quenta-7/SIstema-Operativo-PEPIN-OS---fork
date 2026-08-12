
/* io.h - Abstracciones para operaciones de E/S a nivel de registros y puertos de hardware */

/* desactiva las interrupciones del procesador (limpia el flag IF) */
#define cli asm("cli"::)

/* reactiva las interrupciones del procesador (activa el flag IF) */
#define sti asm("sti"::)

/* escribe un byte en el puerto de hardware especificado */
#define outb(port,value) \
	asm volatile ("outb %%al, %%dx" :: "d" (port), "a" (value));

/* escribe un byte en un puerto de hardware y realiza una pequeña pausa de temporización */
#define outbp(port,value) \
	asm volatile ("outb %%al, %%dx; jmp 1f; 1:" :: "d" (port), "a" (value));

/* lee un byte desde el puerto de hardware especificado */
#define inb(port) ({    \
	unsigned char _v;       \
	asm volatile ("inb %%dx, %%al" : "=a" (_v) : "d" (port)); \
        _v;     \
})
