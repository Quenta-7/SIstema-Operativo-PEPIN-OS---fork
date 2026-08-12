/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/pic.c
 * Descripción: Inicialización y remapeo de los vectores de interrupción de los
 *              controladores PIC 8259A maestro y esclavo (puertos 0x20 y 0xA0).
 * ==============================================================================
 */

#include "io.h"

/*
 * Configura los PICs maestro y esclavo remapeando las interrupciones IRQ 0-15
 * a los vectores de la IDT 32-47 para evitar conflictos con las excepciones de la CPU.
 */
void init_pic(void)
{
	/* Inicialización de ICW1 (Initialization Command Word 1): Iniciar secuencia de comandos */
	outb(0x20, 0x11);
	outb(0xA0, 0x11);

	/* Inicialización de ICW2: Reasignar vector base del PIC Maestro a 32 (0x20) y Esclavo a 96 (0x70) */
	outb(0x21, 0x20);	/* IRQ 0..7 mapeadas a vectores IDT 32..39 */
	outb(0xA1, 0x70);	/* IRQ 8..15 mapeadas a vectores IDT 96..103 */

	/* Inicialización de ICW3: Indicar conexión en cascada entre Maestro y Esclavo */
	outb(0x21, 0x04);       /* Conectar esclavo a IRQ2 del maestro */
	outb(0xA1, 0x02);       /* Identificador de cascada en esclavo (IRQ2) */

	/* Inicialización de ICW4: Configurar modo 8086 x86 */
	outb(0x21, 0x01);
	outb(0xA1, 0x01);

	/* Desenmascarar todas las líneas de interrupción (MSR) habilitándolas */
	outb(0x21, 0x0);
	outb(0xA1, 0x0);
}
