/* ============================================================
 * kernel.c — Núcleo principal del OS (Capítulo XVI)
 * Inicializa hardware, activa paginación con RAM real (Multiboot)
 * y lanza dos tareas de usuario con el planificador round-robin.
 * ============================================================ */
#include "types.h"    /* Tipos básicos: u8, u16, u32, uchar */
#include "lib.h"      /* memcpy para copiar código de tareas */
#include "gdt.h"      /* GDT, TSS, init_gdt() */
#include "screen.h"   /* printk, putcar, hide_cursor */
#include "io.h"       /* inb/outb para puertos de hardware */
#include "idt.h"      /* IDT, init_idt() */
#include "mm.h"       /* init_mm(), pd_create(), get_page_frame() */
#include "process.h"  /* load_task(), p_list[], n_proc */
#include "boot.h"     /* struct multiboot_info: info de RAM detectada por GRUB */

void init_pic(void); /* Declaración adelantada: definida en pic.c */

/* ok_msg — Imprime "OK" en verde al final de cada paso de inicialización */
void ok_msg(void)
{
	kX = 60;            /* Mueve el cursor a la columna 60 (derecha de la pantalla) */
	kattr = 0x0A;       /* Color verde brillante (0x0A = 0000 1010) sobre fondo negro */
	printk("OK\n");     /* Imprime el texto "OK" en verde */
	kattr = 0x07;       /* Restaura color blanco normal (0x07 = 0000 0111) */
}

/* task1 — Primera tarea de usuario (corre en ring 3)
 * Se comunica con el kernel usando la syscall int $0x30 (syscall 1 = imprimir)
 * Su código se copia a la dirección física 0x200000 y se mapea en 0x40000000 */
void task1(void)
{
	char *msg = (char *) 0x40001000; /* Puntero al buffer de mensaje en el espacio de usuario
	                                   * 0x40001000 = USER_OFFSET + 4KB (justo después del código) */
	int i; /* Variable de espera para el bucle de delay */

	/* Construye el string "task1\n" byte a byte en la dirección 0x40001000 */
	msg[0] = 't';
	msg[1] = 'a';
	msg[2] = 's';
	msg[3] = 'k';
	msg[4] = '1';
	msg[5] = '\n';
	msg[6] = 0;  /* Terminador nulo del string */

	while (1) {
		/* Invoca la syscall 1 (imprimir string) via int $0x30:
		 *   EBX = msg  → puntero al mensaje a imprimir
		 *   EAX = 0x01 → número de syscall (imprimir)
		 *   int $0x30  → dispara la interrupción de syscall (vector 48 de la IDT) */
		asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30":: "m"(msg));
		for (i = 0; i < 10000; i++); /* Delay activo: ~10000 iteraciones antes de volver a imprimir */
	}

	return;			/* never go there — el bucle es infinito, esta línea nunca se ejecuta */
}

/* task2 — Segunda tarea de usuario (corre en ring 3)
 * Igual que task1 pero con un delay mayor (1 000 000 iteraciones vs 10 000)
 * Su código se copia a la dirección física 0x300000 y se mapea en 0x40000000 */
void task2(void)
{
	char *msg = (char *) 0x40001000; /* Buffer de mensaje en espacio de usuario (0x40001000) */
	int i; /* Variable de espera */

	/* Construye el string "task2\n" byte a byte */
	msg[0] = 't';
	msg[1] = 'a';
	msg[2] = 's';
	msg[3] = 'k';
	msg[4] = '2';  /* Único byte que diferencia task2 de task1 */
	msg[5] = '\n';
	msg[6] = 0;    /* Terminador nulo */

	while (1) {
		/* Syscall 1 para imprimir: EBX=msg, EAX=1, int $0x30 */
		asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30":: "m"(msg));
		for (i = 0; i < 1000000; i++); /* Delay 100× mayor que task1: imprime mucho menos frecuente */
	}

	return;			/* never go there */
}

/* kmain — Función principal del kernel, llamada por boot.asm
 *
 * Parámetro:
 *   mbi → puntero a la estructura multiboot_info llenada por GRUB
 *         Contiene: low_mem (RAM baja en KB), high_mem (RAM extendida en KB)
 *
 * GRUB coloca la dirección de mbi en EBX antes de saltar al kernel;
 * boot.asm la empuja en la pila y llama a kmain(mbi).
 */
void kmain(struct multiboot_info *mbi)
{
	printk("Pepin is booting...\n"); /* Primer mensaje: confirma que el kernel arrancó */
	/* Imprime la RAM detectada por GRUB:
	 *   low_mem  = RAM convencional (< 1 MB), típicamente 639 KB
	 *   high_mem = RAM extendida (> 1 MB), típicamente 130000+ KB (~128 MB) */
	printk("RAM detected : %uk (lower), %uk (upper)\n", mbi->low_mem, mbi->high_mem);

	cli; /* Deshabilita interrupciones durante la inicialización del hardware */

	/* Initialisation de la GDT et des segments */
	printk("Loading GDT"); /* Imprime el paso antes de inicializar */
	init_gdt();            /* Crea los 8 descriptores de segmento y carga el registro GDTR */
	/* Recarga SS con selector 0x18 (pila kernel ring 0) y
	 * establece ESP en 0x1FFF0 (justo por debajo de 128 KB) */
	asm("   movw $0x18, %ax \n \
                movw %ax, %ss \n \
                movl $0x1FFF0, %esp");
	ok_msg(); /* Imprime "OK" en verde en la columna 60 */

	printk("Loading IDT"); /* Imprime el paso */
	init_idt();            /* Registra los 255 vectores de interrupción en la IDT */
	ok_msg();

	printk("Configure PIC"); /* Imprime el paso */
	init_pic();              /* Inicializa los PICs 8259A maestro y esclavo */
	ok_msg();

	printk("Loading Task Register"); /* Imprime el paso */
	/* Carga el Task Register con el selector 0x38 (descriptor TSS en la GDT)
	 * La CPU usará el TSS para cambiar de pila al recibir interrupciones desde ring 3 */
	asm("	movw $0x38, %ax; ltr %ax");
	ok_msg();

	printk("Enabling paging"); /* Imprime el paso */
	/* Inicializa el gestor de memoria usando high_mem de GRUB para saber cuánta RAM hay.
	 * A diferencia de caps anteriores (4 MB fijos), aquí se usa la RAM real detectada */
	init_mm(mbi->high_mem);
	ok_msg();

	/* Carga las dos tareas de usuario en memoria:
	 *   task1: se copia a dirección física 0x200000 (2 MB), tamaño 0x2000 bytes (8 KB)
	 *   task2: se copia a dirección física 0x300000 (3 MB), tamaño 0x2000 bytes (8 KB)
	 * Cada tarea obtiene su propio Page Directory y pila de kernel */
	load_task((u32 *) 0x200000, (u32 *) & task1, 0x2000);
	load_task((u32 *) 0x300000, (u32 *) & task2, 0x2000);

	kattr = 0x47; /* Color azul+blanco (0x47 = 0100 0111) para el mensaje final */
	printk("Interrupts are enable. System is ready !\n\n");
	kattr = 0x07; /* Restaura color blanco normal */
	hide_cursor(); /* Oculta el cursor parpadeante de la consola VGA */

	sti; /* Habilita interrupciones: el reloj (IRQ0) comenzará a llamar al planificador */

	while (1); /* Bucle infinito del kernel: las tareas corren por las interrupciones del timer */
}
