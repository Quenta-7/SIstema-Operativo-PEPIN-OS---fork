#include "types.h"
#include "lib.h"
#include "io.h"
#include "idt.h"

struct idtr kidtr;            /* Instanciación física de la estructura del registro IDTR */
struct idtdesc kidt[IDTSIZE]; /* Instanciación física de la Tabla IDT */

/* Prototipos de stubs de bajo nivel en Assembly (int.asm) */
void _asm_default_int(void);
void _asm_exc_GP(void);
void _asm_exc_PF(void);
void _asm_irq_0(void);
void _asm_irq_1(void);
void _asm_syscalls(void);

/*
 * init_idt_desc — Inicializa una entrada (descriptor de compuerta) en la IDT.
 * 'desc' es la dirección lineal del descriptor que se desea configurar.
 * 'type' determina el tipo de compuerta (por ejemplo, INTGATE o TRAPGATE).
 */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc *desc)
{
	desc->offset0_15 = (offset & 0xffff);            /* Bits 0-15 del offset */
	desc->select = select;                            /* Selector de segmento de código (0x08) */
	desc->type = type;                                /* Atributo de compuerta y DPL */
	desc->offset16_31 = (offset & 0xffff0000) >> 16; /* Bits 16-31 del offset */
	return;
}

/*
 * init_idt — Inicializa la Tabla de Descriptores de Interrupción (IDT)
 * y carga el registro IDTR del procesador.
 */
void init_idt(void)
{
	int i;

	/* 1. Inicialización de los descriptores por defecto con el manejador genérico */
	for (i = 0; i < IDTSIZE; i++) 
		init_idt_desc(0x08, (u32) _asm_default_int, INTGATE, &kidt[i]);

	/* 2. Configuración de excepciones reservadas por hardware (0 a 31) */
	init_idt_desc(0x08, (u32) _asm_exc_GP, INTGATE, &kidt[13]);	/* #GP: General Protection Fault */
	init_idt_desc(0x08, (u32) _asm_exc_PF, INTGATE, &kidt[14]);     /* #PF: Page Fault */

	/* 3. Configuración de manejadores para interrupciones de hardware externos (IRQ) */
	init_idt_desc(0x08, (u32) _asm_irq_0, INTGATE, &kidt[32]);	/* IRQ 0: Reloj del sistema (Timer) */
	init_idt_desc(0x08, (u32) _asm_irq_1, INTGATE, &kidt[33]);	/* IRQ 1: Teclado */

	/* 4. Configuración del manejador de llamada al sistema (syscall) - int 0x30 */
	/* Usamos TRAPGATE para que las interrupciones permanezcan habilitadas durante la syscall */
	init_idt_desc(0x08, (u32) _asm_syscalls, TRAPGATE, &kidt[48]); 

	/* 5. Configurar el puntero de registro IDTR */
	kidtr.limite = IDTSIZE * 8;
	kidtr.base = IDTBASE;

	/* 6. Copiar la tabla IDT estructurada localmente a su dirección física de destino (IDTBASE) */
	memcpy((char *) kidtr.base, (char *) kidt, kidtr.limite);

	/* 7. Cargar el registro de hardware IDTR de la CPU */
	asm("lidtl (kidtr)");
}
