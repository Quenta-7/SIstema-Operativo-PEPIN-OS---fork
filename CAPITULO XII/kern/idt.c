/* ============================================================
 * idt.c — Inicialización de la Tabla de Descriptores de Interrupciones (IDT)
 * Capítulo X — Registra manejadores para excepciones e IRQs de hardware
 * ============================================================ */

#include "types.h"  /* Tipos básicos: u8, u16, u32 */
#include "lib.h"    /* memcpy para copiar la IDT a su dirección física */
#include "io.h"     /* Acceso a puertos de E/S (no usado directamente aquí) */

/* Definiciones propietarias de idt.c:
 * Las variables kidtr y kidt se declaran como extern en idt.h,
 * pero se DEFINEN (se reserva memoria) aquí y solo aquí */
#include "idt.h"
struct idtr kidtr;              /* Registro IDTR: base + límite de la IDT */
struct idtdesc kidt[IDTSIZE];   /* Tabla IDT: array de 255 descriptores de 8 bytes */

/* Declaraciones de las funciones de ensamblador definidas en int.asm
 * Estas son los stubs ASM que salvan registros antes de llamar al manejador C */
void _asm_default_int(void); /* Manejador genérico para interrupciones no configuradas */
void _asm_exc_GP(void);      /* Manejador de excepción #GP (General Protection Fault) */
void _asm_irq_0(void);       /* Manejador de IRQ 0: temporizador del sistema (PIT 8253) */
void _asm_irq_1(void);       /* Manejador de IRQ 1: teclado PS/2 (controlador 8042) */

/* ============================================================
 * init_idt_desc — Rellena un descriptor de la IDT
 *
 * Un descriptor de la IDT (gate descriptor) tiene 8 bytes:
 *   - offset:  dirección del manejador de interrupción (32 bits, partida en 2 campos)
 *   - select:  selector de segmento de código donde está el manejador
 *   - type:    tipo de gate (INTGATE, TRAPGATE) + DPL + P
 *
 * Parámetros:
 *   select  → selector del segmento de código (normalmente 0x08 = código kernel)
 *   offset  → dirección virtual de la función manejadora
 *   type    → tipo de descriptor (INTGATE=0x8E00 o TRAPGATE=0xEF00)
 *   desc    → puntero al descriptor a inicializar en kidt[]
 * ============================================================ */
void init_idt_desc(u16 select, u32 offset, u16 type, struct idtdesc *desc)
{
    /* Bits 0-15 del offset: parte baja de la dirección del manejador */
    desc->offset0_15 = (offset & 0xffff);

    /* Selector de segmento: 0x08 = código del kernel (ring 0)
     * La CPU cambia a este segmento al ejecutar el manejador */
    desc->select = select;

    /* Tipo de gate:
     *   INTGATE  = 0x8E00: P=1, DPL=0, tipo=interrupt gate (deshabilita IF automáticamente)
     *   TRAPGATE = 0xEF00: P=1, DPL=3, tipo=trap gate (mantiene IF intacto, accesible desde ring 3) */
    desc->type = type;

    /* Bits 16-31 del offset: parte alta de la dirección del manejador */
    desc->offset16_31 = (offset & 0xffff0000) >> 16;
    return;
}

/* ============================================================
 * init_idt — Inicializa la IDT completa y la carga en el CPU
 *
 * Configura 255 entradas:
 *   - Todas por defecto apuntan al manejador genérico _asm_default_int
 *   - Vector 13 (#GP): fallo de protección general
 *   - Vector 32 (IRQ 0): temporizador del sistema
 *   - Vector 33 (IRQ 1): teclado
 * ============================================================ */
void init_idt(void)
{
    int i; /* Índice para recorrer las 255 entradas de la IDT */

    /* Inicializa TODAS las entradas con el manejador genérico
     * Si llega una interrupción inesperada, imprime "interrupt" y continúa */
    for (i = 0; i < IDTSIZE; i++)
        init_idt_desc(0x08,                 /* Selector: segmento código kernel */
                      (u32) _asm_default_int, /* Dirección del manejador genérico */
                      INTGATE,              /* Tipo: interrupt gate (DPL=0) */
                      &kidt[i]);            /* Entrada i de la IDT */

    /* Vector 13 → Excepción #GP (General Protection Fault)
     * Ocurre cuando: instrucción privilegiada en ring 3, acceso a segmento
     * inválido, violación de límite de segmento, etc.
     * El manejador imprime "#GP" y detiene el sistema con hlt */
    init_idt_desc(0x08, (u32) _asm_exc_GP, INTGATE, &kidt[13]);

    /* Vector 32 (0x20) → IRQ 0: Temporizador del sistema (PIT 8253)
     * El PIC remapea la IRQ 0 al vector 32 (0x20).
     * Frecuencia: ~100 Hz (configurada en pic.c)
     * El manejador isr_clock_int() incrementa un contador y cada 100 ticks
     * imprime un punto '.' en pantalla (~1 punto por segundo) */
    init_idt_desc(0x08, (u32) _asm_irq_0, INTGATE, &kidt[32]);

    /* Vector 33 (0x21) → IRQ 1: Teclado PS/2 (controlador 8042)
     * El manejador isr_kbd_int() lee el scancode del puerto 0x60,
     * lo convierte a carácter usando el mapa kbdmap[] y lo imprime */
    init_idt_desc(0x08, (u32) _asm_irq_1, INTGATE, &kidt[33]);

    /* --- Configura el registro IDTR ---
     * El IDTR tiene 6 bytes: 2 bytes de límite + 4 bytes de base */

    /* Límite = número de entradas × 8 bytes por descriptor */
    kidtr.limite = IDTSIZE * 8;

    /* Base = dirección física 0x800 (IDTBASE) donde residirá la IDT
     * 0x800 = 2048 bytes: zona baja de la memoria, por debajo del kernel */
    kidtr.base = IDTBASE;

    /* Copia la tabla kidt[] a su dirección física destino (0x800) */
    memcpy((char *) kidtr.base, (char *) kidt, kidtr.limite);

    /* Carga el registro IDTR con la dirección y tamaño de la IDT
     * lidtl = Load Interrupt Descriptor Table (versión de 32 bits) */
    asm("lidtl (kidtr)");
}
