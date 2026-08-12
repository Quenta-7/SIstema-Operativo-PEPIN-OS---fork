#include "types.h"
#include "lib.h"
#include "io.h"
#define __IDT__
#include "idt.h"

/* Prototipos de los stubs de bajo nivel en Assembly (int.asm) */
void _asm_default_int(void);
void _asm_exc_GP(void);
void _asm_exc_PF(void);
void _asm_irq_0(void);
void _asm_irq_1(void);
void _asm_syscalls(void);

/*
 * init_idt_desc — Inicializa una entrada (descriptor de compuerta) en la IDT.
 * desc: Dirección lineal del descriptor a inicializar.
 */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc *desc)
{
	desc->offset0_15 = (offset & 0xffff);            /* Bits 0-15 del offset */
	desc->select = select;                            /* Selector del segmento de código (0x08) */
	desc->type = type;                                /* Atributo de compuerta y DPL */
	desc->offset16_31 = (offset & 0xffff0000) >> 16; /* Bits 16-31 del offset */
	return;
}

/*
 * init_idt — Configura las interrupciones en la IDT y carga el registro IDTR.
 */
void init_idt(void)
{
	int i;

	/* 1. Inicialización de los descriptores por defecto con el manejador genérico */
	for (i = 0; i < IDTSIZE; i++) 
		init_idt_desc(0x08, (u32) _asm_default_int, INTGATE, &kidt[i]);

	/* 2. Configurar excepciones del procesador */
	init_idt_desc(0x08, (u32) _asm_exc_GP, INTGATE, &kidt[13]);	/* #GP: Fallo de Protección General */
	init_idt_desc(0x08, (u32) _asm_exc_PF, INTGATE, &kidt[14]);     /* #PF: Fallo de Página */

	/* 3. Configurar interrupciones externas por hardware (IRQ) */
	init_idt_desc(0x08, (u32) _asm_irq_0, INTGATE, &kidt[32]);	/* IRQ 0: Reloj */
	init_idt_desc(0x08, (u32) _asm_irq_1, INTGATE, &kidt[33]);	/* IRQ 1: Teclado */

	/* 4. Configurar compuerta de llamada al sistema (syscall) - int 0x30 */
	/* Usamos TRAPGATE para permitir interrupciones durante la syscall */
	init_idt_desc(0x08, (u32) _asm_syscalls, TRAPGATE, &kidt[48]); 

	/* 5. Inicialización de la estructura para el registro IDTR */
	kidtr.limite = IDTSIZE * 8;
	kidtr.base = IDTBASE;

	/* 6. Copiar la IDT estructurada a su dirección de destino física (IDTBASE) */
	memcpy((char *) kidtr.base, (char *) kidt, kidtr.limite);

	/* 7. Cargar el registro IDTR de la CPU */
	asm("lidtl (kidtr)");
}
