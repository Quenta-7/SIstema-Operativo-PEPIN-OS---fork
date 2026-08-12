#include "types.h"
#include "screen.h"

/* Manejador de interrupción por defecto */
void isr_default_int(void)
{
	print("interrupción\n");
}

/* Manejador de la interrupción del reloj (PIT) */
void isr_clock_int(void)
{
	static int tic = 0;
	static int sec = 0;
	tic++;
	if (tic % 100 == 0) {
		sec++;
		tic = 0;
		print("reloj\n");
	}
}

/* Manejador de la interrupción del teclado */
void isr_kbd_int(void)
{
	print("teclado\n");
}

