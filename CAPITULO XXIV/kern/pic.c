/* pic.c — Programación (simplified) del 8259A (Programmable Interrupt
 * Controller). Se usan dos PIC (rector+esclavo) para extender las 8 IRQ
 * básicas a 16. Reprogramar es imprescindible, porque el firmware asigna
 * los vectores 0-7 que chocan con las excepciones del procesador. */

#include "io.h"		/* outb(): escritura a puertos. */

void init_pic(void)
{
	/* Initialisation de ICW1 */
	outb(0x20, 0x11);		/* ICW1 al maestro: modo cascada ./ "IF" (reinit). */
	outb(0xA0, 0x11);		/* ICW1 al esclavo igual. */

	/* ICW2: pone la base de los vectores de interrupción */
	outb(0x21, 0x20);	/* vecteur de depart = 32 */	/* maestro mapea IRQ0-7 a 32-39 */
	outb(0xA1, 0x70);	/* vecteur de depart = 96 */	/* esclavo a 96-103. */

	/* ICW3: indica cómo se cascoldan los dos PICs */
	outb(0x21, 0x04);		/* maestro: su IRQ2 lleva al esclavo. */
	outb(0xA1, 0x02);		/* esclavo: conectado al IRQ2 del maestro. */

	/* ICW4: 8086/8088 (modo 80x86). */
	outb(0x21, 0x01);
	outb(0xA1, 0x01);

	/* Desenmascara (habilita) TODAS las interrupciones */
	outb(0x21, 0x0);		/* maestro: máscara=0 (todas activas). */
	outb(0xA1, 0x0);		/* esclavo: máscara=0 (todas activas). */
}