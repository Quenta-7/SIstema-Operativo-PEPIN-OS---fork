#include "types.h"
#include "lib.h"
#include "gdt.h"
#include "screen.h"
#include "io.h"
#include "idt.h"

void init_pic(void);

int main(void);

/*
 * _start — Punto de entrada inicial del kernel tras saltar desde bootsect.asm.
 * Inicializa la GDT a nivel de C y configura la pila de Ring 0.
 */
void _start(void)
{
	kY = 16;
	kattr = 0x0E; /* Amarillo sobre fondo negro */

	/* Inicialización de la GDT y de los registros de segmento */
	init_gdt();

	/* Inicialización del puntero de pila %esp a 0x20000 (128 KB) */
	asm("   movw $0x18, %ax \n \
                movw %ax, %ss \n \
                movl $0x20000, %esp");

	main(); /* Saltar a la función principal main */
}

/*
 * main — Función principal del kernel para el Capítulo XII.
 * Inicializa la IDT, PIC, el Registro de Tarea (TSS), Paginación,
 * y habilita las interrupciones por hardware.
 */
int main(void)
{
	print("kernel : gdt loaded\n");

	/* Inicializar la Tabla de Descriptores de Interrupción */
	init_idt();
	print("kernel : idt loaded\n");

	/* Configurar el controlador programable de interrupciones (PIC) */
	init_pic();
	print("kernel : pic configured\n");

	hide_cursor();

	/* Inicialización del TSS (Task State Segment) */
	/* 0x38 apunta a la entrada 7 de la GDT (Descriptor TSS) */
	asm("	movw $0x38, %ax \n \
		ltr %ax");
	print("kernel : tr loaded\n");

	/* Habilitar la gestión de memoria y paginación */
	init_mm();
	kattr = 0x47; /* Blanco sobre fondo azul */
	print("kernel : paging enable\n");
	kattr = 0x0E; /* Amarillo sobre fondo negro */

	sti; /* Habilitar interrupciones de hardware */
	print("kernel : interrupts enable\n");
	kattr = 0x07; /* Blanco normal */

	while (1); /* Bucle infinito */
}
