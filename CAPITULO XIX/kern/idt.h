/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/idt.h
 * Descripción: Definición de estructuras de la Tabla de Descriptores de
 *              Interrupciones (IDT) y del registro IDTR.
 * ==============================================================================
 */

#ifndef __IDT_H__
#define __IDT_H__

#include "mm.h"

/* Tipos de puertas de interrupción para la IDT */
#define INTGATE  0x8E00		/* Puerta de interrupción (deshabilita interrupciones automáticamente) */
#define TRAPGATE 0xEF00		/* Puerta de trampa (permite llamadas al sistema desde modo usuario) */

/*
 * Descriptor de puerta de interrupción (8 bytes).
 */
struct idtdesc {
	u16 offset0_15;    /* Bits 0-15 de la dirección del manejador (offset) */
	u16 select;        /* Selector de segmento de código (ej. 0x08 para kernel) */
	u16 type;          /* Tipo de puerta y nivel de privilegio (DPL) */
	u16 offset16_31;   /* Bits 16-31 de la dirección del manejador */
} __attribute__ ((packed));

/*
 * Estructura del registro IDTR (cargado con lidt).
 */
struct idtr {
	u16 limite;        /* Tamaño límite de la IDT en bytes menos 1 */
	u32 base;          /* Dirección física donde reside la IDT */
} __attribute__ ((packed));

extern struct idtr kidtr;            /* Registro IDTR del kernel */
extern struct idtdesc kidt[IDTSIZE];  /* Tabla IDT del kernel */

/* Inicializa un descriptor específico dentro de la IDT */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc *desc);

/* Inicializa la tabla IDT completa */
void init_idt(void);

/* Configura el controlador programable de interrupciones (PIC 8259A) */
void init_pic(void);

#endif /* __IDT_H__ */
