/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/interrupt.c
 * Descripción: Manejadores C de interrupciones y excepciones (ISR).
 *              Incluye excepciones #GP, #PF, el reloj del sistema (conmutación de
 *              procesos vía schedule()) y lecturas del teclado PS/2.
 * ==============================================================================
 */

#include "types.h"
#include "screen.h"
#include "io.h"
#include "kbd.h"
#include "lib.h"
#include "process.h"
#include "schedule.h"

/* Manejador de interrupción genérico no especificado */
void isr_default_int(void)
{
	printk("interrupt\n");
}

/* Manejador de excepción de Falla de Protección General (#GP) */
void isr_GP_exc(void)
{
	printk("#GP\n");
	asm("hlt");     /* Detener la ejecución */
}

/* Manejador de excepción de Falla de Página (#PF) */
void isr_PF_exc(void)
{
	u32 faulting_addr;
	u32 eip;

	/* Extraer el EIP causante desde la pila y la dirección no mapeada en CR2 */
 	asm(" 	movl 60(%%ebp), %%eax; \
    		mov %%eax, %0;         \
		mov %%cr2, %%eax;      \
		mov %%eax, %1": "=m"(eip), "=m"(faulting_addr): );

	printk("#PF en eip: %p. cr2: %p\n", eip, faulting_addr);

	asm("hlt");     /* Detener el sistema */
}

/* Manejador de interrupción del reloj del sistema (IRQ0 - PIT 8254) */
void isr_clock_int(void)
{
	static int tic = 0;
	static int sec = 0;
	tic++;
	if (tic % 100 == 0) {
		sec++;
		tic = 0;
	}
	/* Invocar al planificador para conmutar procesos en cada tick */
	schedule();
}

/* Manejador de interrupción del teclado PS/2 (IRQ1) */
void isr_kbd_int(void)
{
	uchar i;
	static int lshift_enable;
	static int rshift_enable;
	static int alt_enable;
	static int ctrl_enable;

	/* Esperar a que el controlador del teclado tenga datos listos (puerto 0x64 bit 0) */
	do {
		i = inb(0x64);
	} while ((i & 0x01) == 0);

	/* Leer el scancode transmitido por el puerto 0x60 */
	i = inb(0x60);
	i--;

	if (i < 0x80) {		/* Tecla presionada (Make code) */
		switch (i) {
		case 0x29:
			lshift_enable = 1;
			break;
		case 0x35:
			rshift_enable = 1;
			break;
		case 0x1C:
			ctrl_enable = 1;
			break;
		case 0x37:
			alt_enable = 1;
			break;
		default:
			/* Imprimir el carácter mapeado en la pantalla VGA */
			putcar(kbdmap
			       [i * 4 + (lshift_enable || rshift_enable)]);
		}
	} else {		/* Tecla liberada (Break code) */
		i -= 0x80;
		switch (i) {
		case 0x29:
			lshift_enable = 0;
			break;
		case 0x35:
			rshift_enable = 0;
			break;
		case 0x1C:
			ctrl_enable = 0;
			break;
		case 0x37:
			alt_enable = 0;
			break;
		}
	}

}
