/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/idt.c
 * Descripción: Configuración e inicialización de la Tabla de Descriptores de
 *              Interrupciones (IDT) y asignación de manejadores en ensamblador.
 * ==============================================================================
 */

#include "types.h"
#include "lib.h"
#include "io.h"
#include "idt.h"
#include "mm.h"

struct idtr kidtr;              /* Registro IDTR del kernel */
struct idtdesc kidt[IDTSIZE];   /* Tabla IDT del kernel */

/* Prototipos de manejadores de interrupción en ensamblador (int.asm) */
void _asm_default_int(void);
void _asm_exc_GP(void);
void _asm_exc_PF(void);
void _asm_irq_0(void);
void _asm_irq_1(void);
void _asm_syscalls(void);

/*
 * Inicializa un descriptor de puerta dentro de la IDT.
 * 'select': Selector de segmento de código (ej. 0x08 para kernel).
 * 'offset': Dirección del manejador en memoria (32 bits).
 * 'type': Tipo de puerta (INTGATE, TRAPGATE).
 * 'desc': Puntero a la estructura idtdesc que será rellenada.
 */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc *desc)
{
	desc->offset0_15 = (offset & 0xffff);
	desc->select = select;
	desc->type = type;
	desc->offset16_31 = (offset & 0xffff0000) >> 16;
	return;
}

/*
 * Inicializa la tabla IDT completa y la carga en la CPU.
 */
void init_idt(void)
{
	int i;

	/* Inicialización de todos los vectores con el manejador por defecto */
	for (i = 0; i < IDTSIZE; i++) 
		init_idt_desc(0x08, (u32) _asm_default_int, INTGATE, &kidt[i]);

	/* Vectores de excepción reservados (0 a 31) */
	init_idt_desc(0x08, (u32) _asm_exc_GP, INTGATE, &kidt[13]);	/* Excepción #GP (General Protection) */
	init_idt_desc(0x08, (u32) _asm_exc_PF, INTGATE, &kidt[14]);     /* Excepción #PF (Page Fault) */

	/* Vectores de interrupciones de hardware (IRQs mapeadas) */
	init_idt_desc(0x08, (u32) _asm_irq_0, INTGATE, &kidt[32]);	/* IRQ0: Reloj del sistema (Timer) */
	init_idt_desc(0x08, (u32) _asm_irq_1, INTGATE, &kidt[33]);	/* IRQ1: Teclado PS/2 */

	/* Vector de llamadas al sistema (int 0x30 = 48) */
	init_idt_desc(0x08, (u32) _asm_syscalls, TRAPGATE, &kidt[48]); 

	/* Configurar los datos del registro IDTR */
	kidtr.limite = IDTSIZE * 8;
	kidtr.base = IDTBASE;

	/* Copiar la IDT a su dirección de memoria física final (IDTBASE = 0x00) */
	memcpy((char *) kidtr.base, (char *) kidt, kidtr.limite);

	/* Cargar el registro IDTR en el procesador */
	asm("lidtl (kidtr)");
}
