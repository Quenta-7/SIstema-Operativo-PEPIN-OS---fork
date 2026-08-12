#include "types.h"
#include "lib.h"
#include "io.h"

#define __IDT__
#include "idt.h"

/* Declaraciones de stubs de ensamblador en int.asm */
void _asm_default_int(void);
void _asm_exc_GP(void);
void _asm_irq_0(void);
void _asm_irq_1(void);
void _asm_syscalls(void);

/*
 * init_idt_desc — Inicializa un descriptor de interrupción (Gate Descriptor) en la IDT.
 * Parámetros:
 *   select: Selector del segmento de código donde reside el manejador (0x08 = kernel).
 *   offset: Dirección de inicio del manejador de interrupción.
 *   type: Atributos y tipo de compuerta (INTGATE = 0x8E00 o TRAPGATE = 0xEF00).
 *   desc: Puntero al descriptor en la IDT.
 */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc *desc)
{
	desc->offset0_15 = (offset & 0xffff);            /* Bits 0-15 de la dirección */
	desc->select = select;                           /* Selector de segmento de código */
	desc->type = type;                               /* Tipo de compuerta y DPL */
	desc->offset16_31 = (offset & 0xffff0000) >> 16; /* Bits 16-31 de la dirección */
	return;
}

/*
 * init_idt — Configura la IDT del sistema y la carga en el procesador.
 * Registra manejadores para la excepción #GP, interrupciones de hardware e int 0x30.
 */
void init_idt(void)
{
	int i;

	/* Inicialización de descriptores por defecto con el manejador genérico */
	for (i = 0; i < IDTSIZE; i++) 
		init_idt_desc(0x08, (u32) _asm_default_int, INTGATE, &kidt[i]);

	/* Registro de la excepción de fallo de protección general (#GP, vector 13) */
	init_idt_desc(0x08, (u32) _asm_exc_GP, INTGATE, &kidt[13]);	/* #GP */

	/* Registro de interrupciones de hardware */
	init_idt_desc(0x08, (u32) _asm_irq_0, INTGATE, &kidt[32]);	/* IRQ 0: Reloj del sistema */
	init_idt_desc(0x08, (u32) _asm_irq_1, INTGATE, &kidt[33]);	/* IRQ 1: Teclado */

	/* Registro de la compuerta de llamadas al sistema (int 0x30)
	 * Se usa TRAPGATE con DPL=3 para que el modo usuario pueda invocarla sin generar #GP */
	init_idt_desc(0x08, (u32) _asm_syscalls, TRAPGATE, &kidt[48]);  

	/* Configura la base y límite del registro IDTR */
	kidtr.limite = IDTSIZE * 8;
	kidtr.base = IDTBASE;

	/* Copia la IDT a su dirección física de destino (0x800) */
	memcpy((char *) kidtr.base, (char *) kidt, kidtr.limite);

	/* Carga el registro IDTR del procesador */
	asm("lidtl (kidtr)");
}

