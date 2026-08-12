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

/* Punto de entrada del kernel (llamado desde el cargador de arranque) */
void _start(void)
{
	kY = 16;
	kattr = 0x0E; /* Amarillo sobre fondo negro */

	/* Inicialización de la GDT y recarga de registros de segmento */
	init_gdt();

	/* Inicialización del registro de segmento de pila SS y del puntero ESP a 0x20000 */
	asm("   movw $0x18, %ax \n \
                movw %ax, %ss \n \
                movl $0x20000, %esp");

	main();
}

/* Tarea de usuario de prueba 1 (ejecutada en Ring 3) */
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
		/* Syscall 1 (imprimir mensaje) pasándole el puntero del mensaje en EBX */
		asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30":: "m"(msg));
		for (i = 0; i < 1000000; i++); /* Pausa de retardo */
	}

	return;			/* nunca se llega aquí */
}

/* Tarea de usuario de prueba 2 (ejecutada en Ring 3) */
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
		/* Syscall 1 (imprimir mensaje) pasándole el puntero del mensaje en EBX */
		asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30":: "m"(msg));
		for (i = 0; i < 1000000; i++); /* Pausa de retardo */
	}

	return;			/* nunca se llega aquí */
}

/* Función principal del núcleo */
int main(void)
{
	printk("kernel : gdt loaded\n");

	/* Inicialización de la Tabla de Descriptores de Interrupción */
	init_idt();
	printk("kernel : idt loaded\n");

	/* Configuración de los controladores PIC maestro y esclavo */
	init_pic();
	printk("kernel : pic configured\n");

	/* Inicialización del TSS cargando el selector 0x38 en el registro de tareas (TR) */
	asm("	movw $0x38, %ax \n \
		ltr %ax");
	printk("kernel : tr loaded\n");

	/* Inicialización de la gestión de memoria y paginación */
	init_mm();
	printk("kernel : paging enable\n");

	/* Ocultar el cursor físico */
	hide_cursor();

	/* Cargar y crear las tareas del planificador */
	load_task((u32 *) 0x100000, (u32 *) & task1, 0x2000);
	load_task((u32 *) 0x200000, (u32 *) & task2, 0x2000);

	kattr = 0x47; /* Blanco sobre fondo rojo */
	printk("kernel : scheduler enable\n");
	kattr = 0x07; /* Restaurar atributos por defecto */
	
	/* Habilitar las interrupciones por hardware (desencadena el temporizador) */
	sti;

	while (1);
}
