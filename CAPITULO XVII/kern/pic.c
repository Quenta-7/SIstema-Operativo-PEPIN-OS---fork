#include "io.h"

/* 
 * init_pic — Inicializa los controladores de interrupción programables (PIC 8259A).
 * Mapea las interrupciones de hardware (IRQ) a los vectores de interrupción correctos
 * en la IDT para evitar solapamientos con las excepciones del procesador.
 */
void init_pic(void)
{
	/* Inicialización de ICW1 (Initialization Control Word 1)
	   Prepara a ambos controladores para recibir palabras de configuración (ICW) */
	outb(0x20, 0x11);
	outb(0xA0, 0x11);

	/* Inicialización de ICW2 (Establece el vector de inicio para las IRQ) */
	outb(0x21, 0x20);	/* IRQ 0-7 del PIC Maestro mapeadas a vectores 32-39 en IDT */
	outb(0xA1, 0x70);	/* IRQ 8-15 del PIC Esclavo mapeadas a vectores 112-119 en IDT */

	/* Inicialización de ICW3 (Configura la conexión en cascada entre Maestro y Esclavo) */
	outb(0x21, 0x04);   /* Indica al Maestro que el Esclavo está conectado en la línea IRQ 2 */
	outb(0xA1, 0x02);   /* Indica al Esclavo su identidad en cascada (conectado a la línea 2) */

	/* Inicialización de ICW4 (Configura el modo de operación, por ejemplo, modo 8086) */
	outb(0x21, 0x01);
	outb(0xA1, 0x01);

	/* Desenmascarar interrupciones (escribiendo 0 a los registros IMR deshabilita la máscara)
	   Esto activa todas las líneas de interrupción de hardware */
	outb(0x21, 0x0);
	outb(0xA1, 0x0);
}
