#include "io.h"

/*
 * init_pic — Inicializa el Controlador Programable de Interrupciones (PIC 8259A)
 * Remapea las interrupciones de hardware (IRQ 0-15) para que no entren en conflicto
 * con las excepciones reservadas de la CPU (vectores 0-31).
 */
void init_pic(void)
{
	/* Inicialización de ICW1 (Initialization Command Word 1)
	 * 0x11 indica que iniciamos la inicialización y que habrá ICW4 */
	outb(0x20, 0x11);  /* Envía ICW1 al PIC maestro (puerto 0x20) */
	outb(0xA0, 0x11);  /* Envía ICW1 al PIC esclavo (puerto 0xA0) */

	/* Inicialización de ICW2 (Initialization Command Word 2)
	 * Define el vector base (desplazamiento) para las IRQs de cada PIC */
	outb(0x21, 0x20);	/* Vector de inicio PIC maestro = 32 (IRQ 0-7 -> vectores 32-39) */
	outb(0xA1, 0x70);	/* Vector de inicio PIC esclavo = 112 (IRQ 8-15 -> vectores 112-119) */

	/* Inicialización de ICW3 (Initialization Command Word 3)
	 * Establece la conexión (cascada) entre el PIC maestro y esclavo */
	outb(0x21, 0x04);  /* Indica al PIC maestro que el esclavo está conectado en la IRQ 2 (bit 2 = 1) */
	outb(0xA1, 0x02);  /* Indica al PIC esclavo su identidad de cascada (IRQ 2) */

	/* Inicialización de ICW4 (Initialization Command Word 4)
	 * Establece el modo de funcionamiento del PIC */
	outb(0x21, 0x01);  /* Modo 8086/88 para el PIC maestro */
	outb(0xA1, 0x01);  /* Modo 8086/88 para el PIC esclavo */

	/* Enmascaramiento de interrupciones (OCW1)
	 * 0x0 habilita todas las IRQs en el PIC maestro y esclavo */
	outb(0x21, 0x0);   /* Desenmascara todas las líneas del PIC maestro */
	outb(0xA1, 0x0);   /* Desenmascara todas las líneas del PIC esclavo */
}

