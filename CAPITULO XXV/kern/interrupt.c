/* interrupt.c — Rutas C de las interrupciones/excepciones del procesador.
 * Los handler en ensamblador (int.asm) llaman a estas funciones. Aquí se
 * atienden: la interrupción genérica, las excepciones #GP y #PF, la IRQ del
 * reloj y la del teclado (que alimenta la consola usada por el shell). */

#include "types.h"
#include "list.h"
#include "screen.h"
#include "io.h"
#include "kbd.h"
#include "lib.h"
#include "process.h"
#include "schedule.h"
#include "mm.h"
#include "kmalloc.h"
#include "syscalls.h"
#include "console.h"

/* Interrupción genérica: se llama ante cualquier vector sin manejador propio. */
void isr_default_int(void)
{
	printk("interrupt\n");		/* solo muestra un mensaje y regresa. */
}

/* Excepción General Protection (#GP): operación con privilegios/segmento inválido. */
void isr_GP_exc(void)
{
	u32 eip; asm(" 	movl 60(%%ebp), %%eax	\n \
		mov %%eax, %0" : "=m"(eip));
	printk("General Protection Fault: eip=%x\n", eip);
	asm("cli; hlt");
}

/*
 * Page Fault (#PF): intento de acceder a una página no presente. Aquí se usa
 * para implementar "demand paging": si la dirección es de usuario, se crea y
 * mapea la página bajo demanda; si no, se aborta el proceso.
 */
void isr_PF_exc(void)
{
	u32 faulting_addr, code;	/* dirección causante y código de error. */
	u32 eip;			/* dirección de la instrucción que falló. */
	struct page *pg;			/* para registrar la página nueva. */

	/* Recuperamos del marco guardado por la interrupción (int.asm) el eip y
	 * el código de error que el hardware empujó; y de CR2 la dirección. */
 	asm(" 	movl 60(%%ebp), %%eax	\n \
		mov %%eax, %0		\n \
		mov %%cr2, %%eax	\n \
		mov %%eax, %1		\n \
 		movl 56(%%ebp), %%eax	\n \
    		mov %%eax, %2"
		: "=m"(eip), "=m"(faulting_addr), "=m"(code));

	/// printk("DEBUG isr_PF_exc() #PF eip:%x cr2:%x code:%x\n", eip, faulting_addr, code);

if (faulting_addr >= USER_OFFSET && faulting_addr < USER_STACK) {
		/* Fallo sobre una dirección de usuario: creamos una página para él. */
		pg = (struct page *) kmalloc(sizeof(struct page)); 	/* elegimos una página física libre y la */
		pg->p_addr = get_page_frame(); 			/* anotamos en el proceso que la usa: */
		pg->v_addr = (char *) (faulting_addr & 0xFFFFF000);	/* marco paginado (al bb negro). */
		list_add(&pg->list, &current->pglist);
			/* la registramos en la lista del proceso. */
		pd_add_page(pg->v_addr, pg->p_addr, PG_USER, current->pd);	/* y la mapeamos en su directorio. */
	} else {		/* No es de usuario: fallo ilegímito. */
		printk("Fallo de segmentación en eip: %x. cr2: %x code: %x\n", eip, faulting_addr, code);
		sys_exit(1);		/* mostramos el error y terminamos el proceso. */
	}
}

void isr_clock_int(void)	/* IRQ0 del reloj de sistema. */
{
	static int tic = 0;		/* cuenta de interrupción. */
	static int sec = 0;		/* segundos transcurridos. */
	tic++;				/* acumula un tic... */
	if (tic % 100 == 0) {		/* cada 100 tics... */
		sec++;			/* ...incrementa los segundos... */
		tic = 0;			/* ...y se reinicia. */
	}
	schedule();			/* cede el control al scheduler (posible cambio de tarea). */
}

void isr_kbd_int(void)		/* IRQ1 teclado. */
{
	uchar i;			/* scancode leído. */
	static int lshift_enable;	/* estado de la Mayús izquierda. */
	static int rshift_enable;	/* estado de la Mayús derecha. */
	static int alt_enable;	/* estado de Alt. */
	static int ctrl_enable;	/* estado de Ctrl. */

	do {				/* esperamos a que el 8042 indique que hay dato: */
		i = inb(0x64);		/* lee el registro de estado del teclado. */
	} while ((i & 0x01) == 0);	/* bit0=1 significa "código disponible". */

	i = inb(0x60);			/* leemos el scancode del puerto de datos. */
	i--;				/* la tabla kbdmap está indexada empezando en 1. */

	if (i < 0x80) {	/* touche enfoncee */	/* Tecla PRESIONADA (bit8 no activo): */
		switch (i) {			/* según qué tecla sea: */
		case 0x29:			/* Mayús izquierda: */
			lshift_enable = 1;	/* quedaria activada. */
			break;
		case 0x35:			/* Mayús derecha: */
			rshift_enable = 1;
			break;
		case 0x1C:			/* Ctrl: */
			ctrl_enable = 1;
			break;
		case 0x37:			/* Alt: */
			alt_enable = 1;
			break;
		default:			/* otras teclas: */
			putc_console(kbdmap	/* traduce el scancode a lo que será... */
				[i * 4 + (lshift_enable || rshift_enable)]);	/* ...según haya shift. */
		}
	} else {	/* touche relachee */		/* Tecla SOLTADA: */
		i -= 0x80;			/* quita el bit de liberación. */
		switch (i) {			/* y según la tecla liberada: */
		case 0x29:			/* Mayús izquierda: */
			lshift_enable = 0;	/* desactivada. */
			break;
		case 0x35:			/* Mayús derecha: */
			rshift_enable = 0;
			break;
		case 0x1C:			/* Ctrl: */
			ctrl_enable = 0;
			break;
		case 0x37:			/* Alt: */
			alt_enable = 0;
			break;
		}
	}

}