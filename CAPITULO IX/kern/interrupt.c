#include "types.h"
#include "screen.h"
#include "io.h"
#include "kbd.h"

/* Manejador de interrupción por defecto */
void isr_default_int(void)
{
	print("interrupción\n");
}

/* Manejador de la interrupción del reloj */
void isr_clock_int(void)
{
	static int tic = 0;
	static int sec = 0;
	tic++;
	if (tic % 100 == 0) {
		sec++;
		tic = 0;
	}
}

/* Manejador de la interrupción del teclado */
void isr_kbd_int(void)
{
	uchar i;
	static int lshift_enable;
	static int rshift_enable;
	static int alt_enable;
	static int ctrl_enable;


	(void)alt_enable;
	(void)ctrl_enable;
	
	/* Esperar a que el buffer del teclado tenga datos */
	do {
		i = inb(0x64);
	} while ((i & 0x01) == 0);

	/* Leer el scancode */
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
			putcar(kbdmap
			       [i * 4 + (lshift_enable || rshift_enable)]);
		}
	} else {		/* Tecla soltada */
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

	show_cursor();
}
