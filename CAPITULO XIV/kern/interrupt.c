#include "types.h"
#include "screen.h"
#include "io.h"
#include "kbd.h"
#include "lib.h"
#include "process.h"
#include "schedule.h"

/* Manejador de interrupción por defecto (para interrupciones no controladas específicamente) */
void isr_default_int(void)
{
	printk("interrupt\n");
}

/* Manejador de excepción de Fallo General de Protección #GP (ocurre por violaciones de acceso a memoria) */
void isr_GP_exc(void)
{
	printk("#GP\n");
	asm("hlt"); /* Detener el procesador */
}

/* Manejador de excepción de Fallo de Página #PF (ocurre al acceder a páginas de memoria no presentes) */
void isr_PF_exc(void)
{
	u32 faulting_addr;
	u32 eip;

	/* 
	 * Se obtiene el EIP que causó el fallo leyendo el marco de pila (pushed by CPU/ASM a un desplazamiento de 60 bytes en EBP).
	 * También se lee el registro de control CR2, el cual almacena de forma automática la dirección lineal que provocó la excepción.
	 */
 	asm(" 	movl 60(%%ebp), %%eax; \
    		mov %%eax, %0;         \
		mov %%cr2, %%eax;      \
		mov %%eax, %1": "=m"(eip), "=m"(faulting_addr): );

	printk("#PF on eip: %p. cr2: %p\n", eip, faulting_addr);

	asm("hlt"); /* Detener el procesador */
}

/* Manejador de la interrupción del reloj del sistema (IRQ 0) */
void isr_clock_int(void)
{
	static int tic = 0;
	static int sec = 0;
	tic++;
	
	/* A 100 Hz, cada 100 tics (1 segundo) incrementamos el contador */
	if (tic % 100 == 0) {
		sec++;
		tic = 0;
	}
	
	/* Invoca al planificador para dar tiempo de CPU a la siguiente tarea lista */
	schedule();
}

/* Manejador de la interrupción del teclado (IRQ 1) */
void isr_kbd_int(void)
{
	uchar i;
	static int lshift_enable;
	static int rshift_enable;
	static int alt_enable;
	static int ctrl_enable;

	/* Esperar a que el controlador del teclado (puerto 0x64) tenga datos listos (bit 0 a 1) */
	do {
		i = inb(0x64);
	} while ((i & 0x01) == 0);

	/* Leer el scancode de la tecla presionada o liberada desde el puerto de datos 0x60 */
	i = inb(0x60);
	i--;

	/* Clasificar según sea tecla presionada (scancodes menores a 0x80) o liberada (mayores a 0x80) */
	if (i < 0x80) {		/* touche enfoncee - Tecla presionada */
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
			/* Escribir en pantalla el carácter correspondiente según el mapa de teclado */
			putcar(kbdmap
			       [i * 4 + (lshift_enable || rshift_enable)]);
		}
	} else {		/* touche relachee - Tecla liberada */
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
