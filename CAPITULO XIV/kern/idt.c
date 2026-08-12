#include "types.h"
#include "lib.h"
#include "io.h"

#define __IDT__
#include "idt.h"

void _asm_default_int(void);
void _asm_exc_GP(void);
void _asm_exc_PF(void);
void _asm_irq_0(void);
void _asm_irq_1(void);
void _asm_syscalls(void);

/*
 * init_idt_desc — Inicializa una entrada (descriptor de compuerta) en la IDT.
 * 'desc' es la dirección en memoria del descriptor.
 * 'type' determina el tipo de compuerta (por ejemplo, INTGATE o TRAPGATE).
 */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc *desc)
{
	desc->offset0_15 = (offset & 0xffff);            /* Bits 0-15 de la dirección de la rutina */
	desc->select = select;                            /* Selector de segmento de código (0x08) */
	desc->type = type;                                /* Bits de tipo e indicadores de privilegio (DPL) */
	desc->offset16_31 = (offset & 0xffff0000) >> 16; /* Bits 16-31 de la dirección de la rutina */
	return;
}

/*
 * init_idt — Esta función inicializa la Tabla de Descriptores de Interrupción (IDT)
 * después de cargar el kernel, rellenando compuertas para excepciones y llamadas.
 */
void init_idt(void)
{
	int i;

	/* 1. Rellenar todas las entradas de la IDT por defecto con la rutina genérica */
	for (i = 0; i < IDTSIZE; i++) 
		init_idt_desc(0x08, (u32) _asm_default_int, INTGATE, &kidt[i]);

	/* 2. Configurar las rutinas de excepción específicas (vectores 0 a 31) */
	init_idt_desc(0x08, (u32) _asm_exc_GP, INTGATE, &kidt[13]);	/* Compuerta para Fallo General de Protección #GP */
	init_idt_desc(0x08, (u32) _asm_exc_PF, INTGATE, &kidt[14]);     /* Compuerta para Fallo de Página #PF */

	/* 3. Configurar los manejadores de interrupciones de hardware externos (IRQ) */
	init_idt_desc(0x08, (u32) _asm_irq_0, INTGATE, &kidt[32]);	/* IRQ 0: Reloj del sistema (Timer) */
	init_idt_desc(0x08, (u32) _asm_irq_1, INTGATE, &kidt[33]);	/* IRQ 1: Teclado */

	/* 4. Configurar la compuerta de llamadas al sistema (int 0x30)
	 * Se usa 'INTGATE | 0x6000' para otorgar privilegios DPL=3, permitiendo
	 * que el código de nivel de usuario invoque esta compuerta de interrupción. */
	init_idt_desc(0x08, (u32) _asm_syscalls, INTGATE | 0x6000, &kidt[48]); 

	/* 5. Configurar la estructura de puntero IDTR */
	kidtr.limite = IDTSIZE * 8;
	kidtr.base = IDTBASE;

	/* 6. Copiar los descriptores IDT locales a su dirección física de destino (IDTBASE) */
	memcpy((char *) kidtr.base, (char *) kidt, kidtr.limite);

	/* 7. Cargar el registro de hardware IDTR con la nueva dirección y límite */
	asm("lidtl (kidtr)");
}
