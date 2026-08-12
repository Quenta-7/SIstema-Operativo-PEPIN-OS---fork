/* idt.h — Tabla de Descriptores de Interrupción (IDT).
 * Define las estructuras del despachador de interrupciones/excepciones y
 * las funciones para construirla y cargar la PIC. */

#include "mm.h"			/* IDTSIZE = nº máximo de entradas de la IDT. */

#define INTGATE  0x8E00		/* Tipo Interrupt Gate para las IRQ/excepciones. */
#define TRAPGATE 0xEF00		/* Tipo Trap Gate para los llamados al sistema (int$0x30). */

/* Descripteur de segment */
struct idtdesc {		/* Descripción de una entrada de la IDT (8 bytes): */
	u16 offset0_15;		/* 16 bits bajos de la dirección de la rutina ISR. */
	u16 select;			/* selector de segmento donde vive la rutina (código). */
	u16 type;			/* tipo de gate + flags (INTGATE/TRAPGATE). */
	u16 offset16_31;		/* 16 bits altos de la dirección de la ISR. */
} __attribute__ ((packed));	/* sin relleno: coincide exactamente con el hardware. */

/* Registre IDTR */
struct idtr {			/* Registro que apunta la IDT (se carga con lidt): */
	u16 limite;			/* tamaño de la tabla menos 1. */
	u32 base;			/* dirección lineal de la IDT en memoria. */
} __attribute__ ((packed));

#ifdef __IDT__				/* Si nos incluyen desde idt.c (definiciones): */
struct idtr kidtr;		/* Registre IDTR */		/* el registro IDTR real. */
struct idtdesc kidt[IDTSIZE];	/* Table de IDT */	/* la tabla real de descriptores. */
#else
extern struct idtr kidtr;			/* Declaración extern del registro IDTR. */
extern struct idtdesc kidt[];			/* Declaración extern de la tabla IDT. */
#endif

void init_idt_desc(u16, u32, u16, struct idtdesc *);	/* Rellena una entrada de la IDT. */
void init_idt(void);			/* Construye y carga la IDT. */
void init_pic(void);			/* Programa el controlador de interrupciones 8259A. */