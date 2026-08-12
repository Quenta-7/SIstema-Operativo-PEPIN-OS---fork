/* idt.c — Construcción de la Tabla de Descriptores de Interrupción (IDT).
 * Rellena la IDT con las rutinas de excepciones (#GP, #PF), las IRQ del PIC
 * (reloj y teclado) y el gate de llama al sistema (int 0x30), y la activa. */

#include "types.h"		/* tipos base. */
#include "lib.h"			/* memcpy. */
#include "io.h"			/* puertos (para init_pic... aunque se define abajo). */
#define __IDT__				/* declara aquí kidtr y kidt (definiciones reales). */
#include "idt.h"
#include "mm.h"			/* IDTSIZE, IDTBASE. */

/* Prototipos de las rutinas en ensamblador (definidas en int.asm). */
void _asm_default_int(void);	/* interrupción genérica por defecto. */
void _asm_exc_GP(void);			/* excepción "General Protection" (#GP). */
void _asm_exc_PF(void);			/* excepción "Page Fault" (#PF). */
void _asm_irq_0(void);				/* interrupción IRQ0 (reloj). */
void _asm_irq_1(void);				/* interrupción IRQ1 (teclado). */
void _asm_syscalls(void);			/* gate de llamada al sistema (int 0x30). */

/*
 * 'init_idt_desc' initialise un descripteur de segment situe en idt.
 * 'desc' est l'adresse lineaire du descripteur à initialiser.
 * L'argument 'type' doit avoir pour valeur INTGATE o TRAPGATE o TASKGATE.
 * Rellena una entrada de la IDT con selector, dirección de la ISR y tipo de gate.
 */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc * desc)
{
	desc->offset0_15 = (offset & 0xffff);			/* 16 bits bajos de la dirección. */
	desc->select = select;				/* selector de segmento. */
	desc->type = type;					/* tipo de gate (INT/TRAP). */
	desc->offset16_31 = (offset & 0xffff0000) >> 16;	/* 16 bits altos. */
	return;
}

/*
 * Cette fonction initialise la IDT apoor boot.
 * Construye la tabla completa y le da r el registre IDTR.
 */
void init_idt(void)
{
	int i;

	/* Initialisation des descripteurs systeme par defaut */
	for (i = 0; i < IDTSIZE; i++)			/* todas las entradas... */
		init_idt_desc(0x08, (u32) _asm_default_int, INTGATE, &kidt[i]);	/* ...a la ISR por defecto. */

	/* Les vecteurs 0 -> 31 sont reserves pour les exceptions */
	init_idt_desc(0x08, (u32) _asm_exc_GP, INTGATE, &kidt[13]);	/* #GP */	/* vector 13 = Fault General Protection. */
	init_idt_desc(0x08, (u32) _asm_exc_PF, INTGATE, &kidt[14]);		/* #PF */	/* vector 14 = Fault Pagina. */

	/* Vecteurs d'interruption */
	init_idt_desc(0x08, (u32) _asm_irq_0, INTGATE, &kidt[32]);	/* horloge */	/* vector 32 = IRQ0 (reloj). */
	init_idt_desc(0x08, (u32) _asm_irq_1, INTGATE, &kidt[33]);	/* clavier */	/* vector 33 = IRQ1 (teclado). */

	/* Appels systeme - int 0x30 */
	init_idt_desc(0x08, (u32) _asm_syscalls, TRAPGATE, &kidt[48]);			/* vector 48 = int 0x30 (llamadas sistema). */

	/* Initialisation de la structure pour IDTR */
	kidtr.limite = IDTSIZE * 8;		/* límite = nº de entradas * 8 bytes. */
	kidtr.base = IDTBASE;			/* base = donde se alojará la IDT. */

	/* Recopie de la IDT a son adresse */
	memcpy((char *) kidtr.base, (char *) kidt, kidtr.limite);	/* copia la tabla a su dirección. */

	/* Chargement du registre IDTR */
	asm("lidtl (kidtr)");			/* instrucción lidt: carga el IDTR y activa la tabla. */
}