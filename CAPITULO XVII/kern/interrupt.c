#include "types.h"
#include "screen.h"
#include "io.h"
#include "kbd.h"
#include "lib.h"
#include "process.h"
#include "schedule.h"

/* Manejador de interrupción por defecto (para vectores sin configurar expresamente) */
void isr_default_int(void)
{
	printk("interrupt\n");
}

/* Manejador de la excepción General Protection Fault #GP */
void isr_GP_exc(void)
{
	printk("#GP\n");
	asm("hlt"); /* Detener el procesador */
}

/* Manejador de la excepción Page Fault #PF */
void isr_PF_exc(void)
{
	u32 faulting_addr;
	u32 eip;

	/* 
	 * Se obtiene el EIP que causó el fallo leyendo el marco de la pila en ensamblador (a 60 bytes en EBP).
	 * También se recupera el valor del registro especial CR2, que contiene la dirección virtual fallida.
	 */
 	asm(" 	movl 60(%%ebp), %%eax; \
    		mov %%eax, %0;         \
		mov %%cr2, %%eax;      \
		mov %%eax, %1": "=m"(eip), "=m"(faulting_addr): );

	printk("#PF on eip: %p. cr2: %p\n", eip, faulting_addr);

	asm("hlt"); /* Detener el procesador */
}

/* Manejador de la interrupción del reloj (IRQ 0) */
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
	/* Invoca al planificador para cambiar de tarea (Round-Robin) en cada tick */
	schedule();
}

/* Manejador de la interrupción del teclado (IRQ 1) */
void isr_kbd_int(void)
{
	uchar i;
	static int lshift_enable;
	static int rshift_enable;
	static int alt_enable __attribute__((unused));
	static int ctrl_enable __attribute__((unused));

	/* Esperar a que el controlador del teclado (puerto de estado 0x64) tenga un byte disponible */
	do {
		i = inb(0x64);
	} while ((i & 0x01) == 0);

	/* Leer el código de escaneo (scancode) desde el puerto de datos del teclado 0x60 */
	i = inb(0x60);
	i--;

	/* Clasificar entre tecla presionada (< 0x80) o liberada (>= 0x80) */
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
			/* Imprimir el carácter correspondiente usando el mapa de teclado */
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
