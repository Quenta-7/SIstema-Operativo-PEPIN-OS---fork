#include "types.h"
#include "screen.h"
#include "io.h"
#include "kbd.h"

/*
 * isr_default_int — Manejador genérico para interrupciones no especificadas
 */
void isr_default_int(void)
{
	print("interrupt\n");
}

/*
 * isr_GP_exc — Manejador de la excepción #GP (Fallo de Protección General)
 * Imprime un error crítico y detiene la CPU.
 */
void isr_GP_exc(void)
{
	print("GP fault\n");
	while (1); /* Bucle de detención */
}

/*
 * isr_clock_int — Manejador de la IRQ 0 (reloj del sistema)
 * Imprime un punto '.' cada 100 ticks (aproximadamente un segundo)
 */
void isr_clock_int(void)
{
	static int tic = 0;
	static int sec = 0;
	tic++;
	if (tic % 100 == 0) {
		sec++;
		tic = 0;
		putcar('.');
	}
}

/*
 * isr_kbd_int — Manejador de la IRQ 1 (teclado PS/2)
 * Lee el scancode del puerto 0x60, procesa teclas modificadoras y escribe
 * el carácter correspondiente en la pantalla VGA.
 */
void isr_kbd_int(void)
{
	uchar i;
	static int lshift_enable; /* Shift izquierdo activo */
	static int rshift_enable; /* Shift derecho activo */
	static int alt_enable;    /* Alt activo (no usado en este capítulo) */
	static int ctrl_enable;   /* Ctrl activo (no usado en este capítulo) */

	/* Espera a que el buffer de salida del controlador de teclado esté listo */
	do {
		i = inb(0x64);
	} while ((i & 0x01) == 0);

	/* Lee el scancode del puerto 0x60 */
	i = inb(0x60);
	i--; /* Ajuste de alineación con el mapa de teclado */

	if (i < 0x80) {		/* touche enfoncee — Tecla presionada */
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
			/* Escribe el carácter convirtiendo el scancode mediante kbdmap */
			putcar(kbdmap
			       [i * 4 + (lshift_enable || rshift_enable)]);
		}
	} else {		/* touche relachee — Tecla soltada */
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

	/* Actualiza la posición del cursor parpadeante en pantalla */
	show_cursor();
}

