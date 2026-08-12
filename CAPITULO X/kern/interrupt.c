/* ============================================================
 * interrupt.c — Manejadores de interrupciones y excepciones
 * Capítulo X — Gestiona reloj del sistema, teclado y fallo #GP
 * ============================================================ */

#include "types.h"   /* Tipos básicos: u8, u16, u32, uchar */
#include "screen.h"  /* Funciones de pantalla: print, putcar, show_cursor */
#include "io.h"      /* Acceso a puertos E/S: inb() para leer teclado y PIC */
#include "kbd.h"     /* Tabla de mapeo kbdmap[]: scancode → carácter ASCII */

/* ============================================================
 * isr_default_int — Manejador de interrupción genérico
 * Se llama cuando llega cualquier interrupción no configurada específicamente.
 * Simplemente imprime "interrupt" para indicar que ocurrió algo inesperado.
 * ============================================================ */
void isr_default_int(void)
{
    print("interrupt\n"); /* Avisa que llegó una interrupción sin manejador propio */
}

/* ============================================================
 * isr_GP_exc — Manejador de excepción #GP (General Protection Fault)
 * Vector 13 de la IDT.
 * Se dispara cuando el CPU detecta una violación de protección:
 *   - Instrucción privilegiada ejecutada desde ring 3
 *   - Acceso a un segmento inválido o más allá de su límite
 *   - Escritura en un segmento de solo lectura
 * ============================================================ */
void isr_GP_exc(void)
{
    print("GP fault\n"); /* Imprime el nombre de la excepción */
    while (1);           /* Bloquea el sistema: un GP fault es un error fatal */
}

/* ============================================================
 * isr_clock_int — Manejador de IRQ 0 (temporizador del sistema)
 * Vector 32 de la IDT. El PIT 8253 genera esta interrupción ~100 veces/segundo.
 * Imprime un punto '.' en pantalla cada 100 ticks (≈ cada 1 segundo).
 * ============================================================ */
void isr_clock_int(void)
{
    static int tic = 0; /* Contador de ticks (variable estática: persiste entre llamadas) */
    static int sec = 0; /* Contador de segundos (informativo) */

    tic++; /* Incrementa el contador de ticks en cada interrupción del timer */

    if (tic % 100 == 0) { /* Cada 100 ticks (~1 segundo a 100 Hz) */
        sec++;             /* Incrementa el contador de segundos */
        tic = 0;           /* Reinicia el contador de ticks */
        putcar('.');       /* Imprime un punto en la posición actual del cursor */
    }
}

/* ============================================================
 * isr_kbd_int — Manejador de IRQ 1 (teclado PS/2)
 * Vector 33 de la IDT. El controlador de teclado 8042 genera esta
 * interrupción cada vez que se presiona o suelta una tecla.
 * Lee el scancode del puerto 0x60 y lo convierte a ASCII usando kbdmap[].
 * ============================================================ */
void isr_kbd_int(void)
{
    uchar i;                       /* Scancode leído del puerto del teclado */
    static int lshift_enable;      /* Estado de la tecla Shift izquierdo (1=presionado) */
    static int rshift_enable;      /* Estado de la tecla Shift derecho (1=presionado) */
    static int alt_enable;         /* Estado de la tecla Alt (no usada actualmente) */
    static int ctrl_enable;        /* Estado de la tecla Ctrl (no usada actualmente) */

    /* Espera hasta que el buffer de salida del controlador 8042 esté lleno
     * Puerto 0x64: registro de estado del controlador de teclado
     * Bit 0 (OBF): Output Buffer Full — el scancode está listo para leer */
    do {
        i = inb(0x64); /* Lee el registro de estado del controlador 8042 */
    } while ((i & 0x01) == 0); /* Espera hasta que el bit OBF sea 1 */

    /* Lee el scancode del puerto de datos del teclado
     * Puerto 0x60: datos del controlador PS/2
     * El scancode es un número que identifica la tecla presionada o soltada */
    i = inb(0x60);

    /* Ajuste: la tabla kbdmap[] usa índices desde 0, pero los scancodes
     * empiezan en 1. Restamos 1 para alinear el índice con la tabla */
    i--;

    if (i < 0x80) {      /* Si el bit 7 es 0: la tecla fue PRESIONADA (make code) */
        switch (i) {
        case 0x29:        /* Scancode 0x2A (antes del --): Shift izquierdo presionado */
            lshift_enable = 1;
            break;
        case 0x35:        /* Scancode 0x36: Shift derecho presionado */
            rshift_enable = 1;
            break;
        case 0x1C:        /* Scancode 0x1D: Ctrl izquierdo presionado */
            ctrl_enable = 1;
            break;
        case 0x37:        /* Scancode 0x38: Alt izquierdo presionado */
            alt_enable = 1;
            break;
        default:          /* Cualquier otra tecla: busca el carácter en la tabla */
            /* kbdmap[i * 4 + shift]:
             *   i * 4      → base para este scancode en la tabla
             *   + 0        → carácter sin Shift
             *   + 1        → carácter con Shift
             * lshift_enable || rshift_enable: 1 si cualquier Shift está activo */
            putcar(kbdmap[i * 4 + (lshift_enable || rshift_enable)]);
        }
    } else {             /* Si el bit 7 es 1: la tecla fue SOLTADA (break code) */
        i -= 0x80;        /* Elimina el bit 7 para obtener el scancode base */
        switch (i) {
        case 0x29:        /* Shift izquierdo soltado */
            lshift_enable = 0;
            break;
        case 0x35:        /* Shift derecho soltado */
            rshift_enable = 0;
            break;
        case 0x1C:        /* Ctrl soltado */
            ctrl_enable = 0;
            break;
        case 0x37:        /* Alt soltado */
            alt_enable = 0;
            break;
        }
    }

    /* Actualiza la posición visible del cursor en pantalla
     * tras cada tecla procesada */
    show_cursor();
}
