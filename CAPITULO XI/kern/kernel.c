#include "types.h"
#include "lib.h"
#include "gdt.h"
#include "screen.h"
#include "io.h"
#include "idt.h"

/* Declaración adelantada: init_pic() está definida en pic.c */
void init_pic(void);

/* Declaración adelantada de la función principal */
int main(void);

/*
 * _start — Punto de entrada real del kernel
 * Es llamado directamente por el bootloader (bootsect.asm)
 */
void _start(void)
{
	/* kY = 16: empezamos a escribir en la fila 16 de la pantalla VGA */
	kY = 16;
	/* kattr = 0x0E: color de texto amarillo sobre fondo negro */
	kattr = 0x0E;

	/* Inicializa la Tabla de Descriptores de Interrupciones (IDT) */
	init_idt();
	print("kernel : idt loaded\n");

	/* Inicializa el Controlador Programable de Interrupciones (PIC) */
	init_pic();
	print("kernel : pic configured\n");

	/* Inicializa la Tabla Global de Descriptores (GDT) */
	init_gdt();
	print("kernel : gdt loaded\n");

	/* Carga el registro TR (Task Register) con el selector del TSS (0x38) */
	asm("	movw $0x38, %ax \n \
		ltr %ax");
	print("kernel : tr loaded\n");

	/* Configura la pila del kernel cargando SS=0x18 y ESP=0x20000 */
	asm("   movw $0x18, %ax \n \
                movw %ax, %ss \n \
                movl $0x20000, %esp");

	/* Llama a la función principal */
	main();
}

/*
 * task1 — Proceso de usuario en modo ring 3
 */
void task1(void)
{
	char *msg = (char *) 0x100;	/* El mensaje estará en el desplazamiento virtual 0x100 (físico: 0x30100) */
	msg[0] = 't';
	msg[1] = 'a';
	msg[2] = 's';
	msg[3] = 'k';
	msg[4] = '1';
	msg[5] = '\n';
	msg[6] = 0;

	/* Realiza la llamada al sistema (syscall 1) pasando el puntero al mensaje en EBX
	 * EAX = 1 (número de syscall), EBX = dirección del mensaje, int 0x30 (desencadena la trap gate) */
	asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30"::"m"(msg));
	while (1);
	return;			/* Línea que nunca se alcanza */
}

/*
 * main — Función principal del kernel
 */
int main(void)
{
	/* Oculta el cursor de hardware VGA */
	hide_cursor();

	/* Copia el código de la función task1 a la dirección física 0x30000 (100 bytes) */
	memcpy((char*) 0x30000, &task1, 100);	

	/* Configura el salto hacia la función task1 en modo usuario (ring 3) */
	kattr = 0x47; /* Texto blanco sobre fondo azul brillante */
	print("Switching to user task (ring3 mode)\n");
	kattr = 0x07; /* Restaura texto gris/blanco sobre fondo negro */
	
	/* Prepara los valores en la pila para simular un retorno de interrupción (IRET) a ring 3:
	 *   - SS de usuario (0x33)
	 *   - ESP de usuario (0x30000)
	 *   - EFLAGS con interrupciones activadas (IF = 0x200)
	 *   - CS de usuario (0x23)
	 *   - EIP de usuario (0x0)
	 * Guarda además ESP kernel (0x20000) en el TSS para retornos de interrupción a kernel.
	 * Por último, cambia DS a datos de usuario (0x2B) y ejecuta iret.
	 */
	asm("   cli \n \
		push $0x33 \n \
		push $0x30000 \n \
		pushfl \n \
		popl %%eax \n \
		orl $0x200, %%eax \n \
		and $0xFFFFBFFF, %%eax \n \
		push %%eax \n \
		push $0x23 \n \
		push $0x0 \n \
		movl $0x20000, %0 \n \
		movw $0x2B, %%ax \n \
		movw %%ax, %%ds \n \
		iret": "=m"(default_tss.esp0):);

	/* Si el IRET falla, el sistema se detiene */
	print("Critical error, halting system\n");
	asm("hlt");
}

