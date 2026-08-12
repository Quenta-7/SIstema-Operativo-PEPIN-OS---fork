#include "types.h"
#include "lib.h"
#include "gdt.h"
#include "screen.h"
#include "io.h"
#include "idt.h"
#include "mm.h"
#include "process.h"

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
 * task1 — Primera tarea de usuario.
 * Escribe un mensaje en su espacio virtual (0x40001000) e invoca la syscall 1.
 */
void task1(void)
{
	char *msg = (char *) 0x40001000;
	int i;

	msg[0] = 't';
	msg[1] = 'a';
	msg[2] = 's';
	msg[3] = 'k';
	msg[4] = '1';
	msg[5] = '\n';
	msg[6] = 0;

	while (1) {
		/* EAX = 1 (Syscall imprimir), EBX = dirección del mensaje */
		asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30":: "m"(msg));
		for (i = 0; i < 100000; i++); /* Delay activo */
	}

	return;			/* never go there */
}

/*
 * task2 — Segunda tarea de usuario.
 */
void task2(void)
{
	char *msg = (char *) 0x40001000;
	int i;

	msg[0] = 't';
	msg[1] = 'a';
	msg[2] = 's';
	msg[3] = 'k';
	msg[4] = '2';
	msg[5] = '\n';
	msg[6] = 0;

	while (1) {
		/* EAX = 1, EBX = dirección del mensaje */
		asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30":: "m"(msg));
		for (i = 0; i < 100000; i++); /* Delay activo */
	}

	return;			/* never go there */
}

/*
 * main — Función principal del kernel.
 * Inicializa la IDT, PIC, el Registro de Tarea (TSS), Paginación,
 * carga las dos tareas e inicia el planificador multitarea.
 */
int main(void)
{
	printk("kernel : gdt loaded\n");

	/* Inicializar la Tabla de Descriptores de Interrupción */
	init_idt();
	printk("kernel : idt loaded\n");

	/* Configurar el controlador programable de interrupciones (PIC) */
	init_pic();
	printk("kernel : pic configured\n");

	/* Inicialización del TSS (Task State Segment) */
	/* 0x38 apunta a la entrada 7 de la GDT (Descriptor TSS) */
	asm("	movw $0x38, %ax \n \
		ltr %ax");
	printk("kernel : tr loaded\n");

	/* Habilitar paginación */
	init_mm();
	printk("kernel : paging enable\n");

	hide_cursor();

	/* Cargar tareas de usuario en memoria física:
	 *   task1 en 0x100000 (1 MB) con 8 KB de tamaño
	 *   task2 en 0x200000 (2 MB) con 8 KB de tamaño */
	load_task((u32 *) 0x100000, (u32 *) & task1, 0x2000);
	load_task((u32 *) 0x200000, (u32 *) & task2, 0x2000);

	kattr = 0x47; /* Blanco sobre fondo azul */
	printk("kernel : scheduler enable\n");
	kattr = 0x07; /* Blanco normal */
	
	sti; /* Habilitar interrupciones de hardware */

	while (1); /* Bucle infinito */
}
