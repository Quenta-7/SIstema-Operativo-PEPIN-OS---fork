#include "types.h"
#include "screen.h"
#include "io.h"
#include "kbd.h"
#include "lib.h"
#include "process.h"
#include "schedule.h"

/* Manejador de interrupción genérico */
void isr_default_int(void)
{
	printk("interrupt\n");
}

/* Manejador para General Protection Fault (#GP) */
void isr_GP_exc(void)
{
	printk("#GP\n");
	asm("hlt");
}

/* Manejador para Page Fault (#PF) */
void isr_PF_exc(void)
{
	u32 faulting_addr;
	u32 eip;

	/*
	 * Se lee el EIP fallido y el registro CR2 (dirección virtual inválida)
	 * desde el marco de pila del manejador.
	 */
 	asm(" 	movl 60(%%ebp), %%eax; \
    		mov %%eax, %0;         \
		mov %%cr2, %%eax;      \
		mov %%eax, %1": "=m"(eip), "=m"(faulting_addr): );

	printk("#PF on eip: %p. cr2: %p\n", eip, faulting_addr);

	asm("hlt");
}

/* Manejador para la interrupción de reloj (IRQ 0) */
void isr_clock_int(void)
{
	static int tic = 0;
	static int sec = 0;
	tic++;
	if (tic % 100 == 0) {
		sec++;
		tic = 0;
		//// putcar('.');
	}
	/* Llamar al planificador multitarea en cada interrupción de reloj */
	schedule();
}

/* Manejador de interrupción de teclado (IRQ 1) */
void isr_kbd_int(void)
{
	uchar i;
	static int lshift_enable;
	static int rshift_enable;
	static int alt_enable;
	static int ctrl_enable;

	/* Esperar a que el controlador del teclado (puerto 0x64) tenga datos listos */
	do {
		i = inb(0x64);
	} while ((i & 0x01) == 0);

	/* Leer el scancode de la tecla presionada desde el puerto de datos 0x60 */
	i = inb(0x60);
	i--;

	if (i < 0x80) {		/* Tecla presionada */
		switch (i) {
		case 0x29:
			lshift_enable = 1;
			break;
		case 0x35:
			rshift_enable = 1;
			break;
		case 0x1C:
			ctrl_enable = 1;
			break;
		case 0x37:
			alt_enable = 1;
			break;
		default:
			/* Escribir carácter mapeado a la pantalla */
			putcar(kbdmap
			       [i * 4 + (lshift_enable || rshift_enable)]);
		}
	} else {		/* Tecla liberada */
		i -= 0x80;
		switch (i) {
		case 0x29:
			lshift_enable = 0;
			break;
		case 0x35:
			rshift_enable = 0;
			break;
		case 0x1C:
			ctrl_enable = 0;
			break;
		case 0x37:
			alt_enable = 0;
			break;
		}
	}

}
