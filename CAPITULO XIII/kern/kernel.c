#include "types.h"
#include "lib.h"
#include "gdt.h"
#include "screen.h"
#include "io.h"
#include "idt.h"
#include "mm.h"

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

/* Tarea de usuario de prueba (ejecutada en Ring 3) */
void task1(void)
{
	/* El mensaje se almacenará en 0x40000100 (mapeado físicamente a 0x100100) */
	char *msg = (char *) 0x40000100;
	msg[0] = 't';
	msg[1] = 'a';
	msg[2] = 's';
	msg[3] = 'k';
	msg[4] = '1';
	msg[5] = '\n';
	msg[6] = 0;

	/* Invoca la syscall 1 (imprimir mensaje) guardando el puntero en EBX e invocando int 0x30 */
	asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30"::"m"(msg));

	while (1);
	return;			/* nunca se llega aquí */
}

/* Función principal del núcleo */
int main(void)
{
	u32 *pd;

	printk("kernel : gdt loaded\n");

	/* Inicialización de la Tabla de Descriptores de Interrupción */
	init_idt();
	printk("kernel : idt loaded\n");

	/* Configuración de los controladores PIC maestro y esclavo */
	init_pic();
	printk("kernel : pic configured\n");

	/* Ocultar el cursor físico */
	hide_cursor();

	/* Inicialización del TSS cargando el selector 0x38 en el registro de tareas (TR) */
	asm("	movw $0x38, %ax \n \
		ltr %ax");
	printk("kernel : tr loaded\n");

	/* Inicialización de la gestión de memoria y paginación identidad */
	init_mm();
	printk("kernel : paging enable\n");

	/* Habilitar interrupciones por hardware */
	sti;
	printk("kernel : interrupts enable\n");

	/* Crear el directorio de páginas para la tarea 1 */
	pd = pd_create_task1();

	/* Copiar 100 bytes del código de la función task1 a la dirección física de destino (0x100000) */
	memcpy((char *) 0x100000, (char *) &task1, 100);
	printk("kernel : create task\n");

	kattr = 0x47; /* Blanco sobre fondo rojo para el mensaje de cambio de contexto */
	printk("kernel : trying switch to user task...\n");
	kattr = 0x07; /* Restaurar atributos por defecto */

	/*
	 * Cambio manual a nivel de privilegio de usuario (Ring 3):
	 * 1. Deshabilitar interrupciones locales.
	 * 2. Cargar el ESP del kernel en Ring 0 dentro del TSS (default_tss.esp0).
	 * 3. Cambiar el Directorio de Páginas (CR3) al de la tarea de usuario (pd).
	 * 4. Simular un stack frame de interrupción empujando:
	 *    - Segmento de pila de usuario (0x33: descriptor 6 con DPL=3)
	 *    - Puntero de pila de usuario (0x40000F00)
	 *    - EFLAGS (con el bit IF=1 habilitado y NT=0 limpiado)
	 *    - Segmento de código de usuario (0x23: descriptor 4 con DPL=3)
	 *    - EIP de usuario (0x40000000)
	 * 5. Cargar los registros de segmento DS, ES, FS y GS con el selector de datos de usuario (0x2B).
	 * 6. Ejecutar iret para saltar a modo usuario.
	 */
	asm ("   cli \n \
		movl $0x20000, %0 \n \
		movl %1, %%eax \n \
		movl %%eax, %%cr3 \n \
		push $0x33 \n \
		push $0x40000F00 \n \
		pushfl \n \
		popl %%eax \n \
		orl $0x200, %%eax \n \
		and $0xFFFFBFFF, %%eax \n \
		push %%eax \n \
		push $0x23 \n \
		push $0x40000000 \n \
		movw $0x2B, %%ax \n \
		movw %%ax, %%ds \n \
		iret" : "=m"(default_tss.esp0) : "m"(pd));

	while (1);
}
