/* ============================================================
 * gdt.c — Inicialización de la Tabla Global de Descriptores (GDT)
 * Capítulo X — Incluye descriptores para ring 0 y ring 3, más TSS
 * ============================================================ */

#include "types.h"  /* Tipos básicos: u8, u16, u32 */
#include "lib.h"    /* memcpy para copiar la GDT a su dirección física */

/* Definir __GDT__ antes de incluir gdt.h hace que el header declare
 * las variables kgdt, kgdtr y default_tss como definiciones reales
 * (no como extern). Solo gdt.c debe definir __GDT__ */
#define __GDT__
#include "gdt.h"


/* ============================================================
 * init_gdt_desc — Rellena un descriptor de segmento de la GDT
 *
 * Un descriptor de segmento x86 tiene 8 bytes y codifica:
 *   - base:   dirección de inicio del segmento (32 bits, partida en 3 campos)
 *   - limite: tamaño del segmento (20 bits, partida en 2 campos)
 *   - acces:  byte de acceso (tipo, DPL, presente)
 *   - other:  flags granularidad y tamaño (D/B, G)
 *
 * Parámetros:
 *   base    → dirección lineal de inicio del segmento
 *   limite  → límite del segmento (en bytes o en páginas según G)
 *   acces   → byte de acceso (ej: 0x9B = código kernel, 0x93 = datos kernel)
 *   other   → flags altos (ej: 0x0D = granularidad página + 32 bits)
 *   desc    → puntero al descriptor a inicializar en la tabla kgdt[]
 * ============================================================ */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other,
                   struct gdtdesc *desc)
{
    /* Bits 0-15 del límite: parte baja de los 20 bits de límite */
    desc->lim0_15 = (limite & 0xffff);

    /* Bits 0-15 de la base: parte baja de los 32 bits de dirección base */
    desc->base0_15 = (base & 0xffff);

    /* Bits 16-23 de la base: parte media de la dirección base */
    desc->base16_23 = (base & 0xff0000) >> 16;

    /* Byte de acceso:
     *   Bit 7 (P):   1 = segmento presente en memoria
     *   Bits 6-5 (DPL): nivel de privilegio (0=ring0, 3=ring3)
     *   Bit 4 (S):   1 = segmento de código/datos (no sistema)
     *   Bits 3-0:    tipo (código/datos/pila, lectura/escritura/ejecución) */
    desc->acces = acces;

    /* Bits 16-19 del límite: parte alta del límite (4 bits) */
    desc->lim16_19 = (limite & 0xf0000) >> 16;

    /* Flags altos (nibble superior del byte de flags):
     *   Bit 3 (G):   1 = granularidad por página (límite en páginas de 4KB)
     *   Bit 2 (D/B): 1 = segmento de 32 bits
     *   Bits 1-0:    reservados (deben ser 0) */
    desc->other = (other & 0xf);

    /* Bits 24-31 de la base: parte alta de la dirección base */
    desc->base24_31 = (base & 0xff000000) >> 24;
    return;
}

/* ============================================================
 * init_gdt — Inicializa la GDT completa y la carga en el CPU
 *
 * Crea 8 descriptores:
 *   [0] → Descriptor nulo (requerido por la arquitectura x86)
 *   [1] → Código kernel  (ring 0, base 0x0, límite 4 GB)
 *   [2] → Datos kernel   (ring 0, base 0x0, límite 4 GB)
 *   [3] → Pila kernel    (ring 0, base 0x0, límite 0)
 *   [4] → Código usuario (ring 3, base 0x30000, límite 1 página)
 *   [5] → Datos usuario  (ring 3, base 0x30000, límite 1 página)
 *   [6] → Pila usuario   (ring 3, base 0x0, límite 0)
 *   [7] → TSS            (Task State Segment, selector 0x38)
 * ============================================================ */
void init_gdt(void)
{
    /* --- Configuración del TSS (Task State Segment) ---
     * El TSS es una estructura que la CPU usa automáticamente al
     * recibir una interrupción desde ring 3, para cambiar a la pila del kernel */

    /* debug_flag = 0: no activa la trampa de depuración del TSS */
    default_tss.debug_flag = 0x00;

    /* io_map = 0: sin mapa de permisos de E/S (el kernel controla todos los puertos) */
    default_tss.io_map = 0x00;

    /* esp0 = 0x20000: dirección de la pila del kernel (128 KB).
     * Cuando ocurre una interrupción desde ring 3, la CPU carga este
     * valor en ESP para usar la pila del kernel */
    default_tss.esp0 = 0x20000;

    /* ss0 = 0x18: selector del segmento de pila del kernel
     * 0x18 = índice 3 en la GDT × 8 = descriptor de pila kernel (ring 0) */
    default_tss.ss0 = 0x18;

    /* --- Inicialización de los 8 descriptores de la GDT --- */

    /* [0] Descriptor nulo: requerido por la especificación x86.
     * Si algún registro de segmento carga el selector 0x00, el CPU genera #GP */
    init_gdt_desc(0x0, 0x0, 0x0, 0x0, &kgdt[0]);

    /* [1] Segmento de CÓDIGO del kernel (ring 0)
     * base=0x0: el segmento empieza en la dirección 0
     * limite=0xFFFFF: límite máximo (1 MB en granularidad byte, o 4 GB con G=1)
     * acces=0x9B: P=1, DPL=0 (ring 0), S=1, tipo=código+ejecutable+legible
     * other=0x0D: G=1 (páginas), D=1 (32 bits) → límite real = 4 GB */
    init_gdt_desc(0x0, 0xFFFFF, 0x9B, 0x0D, &kgdt[1]);

    /* [2] Segmento de DATOS del kernel (ring 0)
     * acces=0x93: P=1, DPL=0 (ring 0), S=1, tipo=datos+escritura */
    init_gdt_desc(0x0, 0xFFFFF, 0x93, 0x0D, &kgdt[2]);

    /* [3] Segmento de PILA del kernel (ring 0)
     * limite=0x0: sin límite explícito (la pila crece hacia abajo)
     * acces=0x97: P=1, DPL=0, S=1, tipo=datos+escritura+expand-down */
    init_gdt_desc(0x0, 0x0, 0x97, 0x0D, &kgdt[3]);

    /* [4] Segmento de CÓDIGO de usuario (ring 3)
     * base=0x30000: el código del proceso usuario está en la dirección física 0x30000 (196 KB)
     * limite=0x1: tamaño de 1 página (4 KB con G=1)
     * acces=0xFF: P=1, DPL=3 (ring 3), S=1, tipo=código+ejecutable+legible */
    init_gdt_desc(0x30000, 0x1, 0xFF, 0x0D, &kgdt[4]);

    /* [5] Segmento de DATOS de usuario (ring 3)
     * base=0x30000: el segmento de datos del proceso también en 0x30000
     * acces=0xF3: P=1, DPL=3 (ring 3), S=1, tipo=datos+escritura */
    init_gdt_desc(0x30000, 0x1, 0xF3, 0x0D, &kgdt[5]);

    /* [6] Segmento de PILA de usuario (ring 3)
     * base=0x0, limite=0x0
     * acces=0xF7: P=1, DPL=3 (ring 3), S=1, tipo=datos+escritura+expand-down */
    init_gdt_desc(0x0, 0x0, 0xF7, 0x0D, &kgdt[6]);

    /* [7] Descriptor del TSS (Task State Segment)
     * base = dirección de la estructura default_tss en memoria
     * limite = 0x67 (103 bytes: tamaño mínimo de un TSS de 32 bits)
     * acces = 0xE9: P=1, DPL=3 (accesible desde ring 3), tipo=TSS disponible de 32 bits */
    init_gdt_desc((u32) & default_tss, 0x67, 0xE9, 0x00, &kgdt[7]);

    /* --- Configura el registro GDTR (apunta a la GDT en memoria) ---
     * El GDTR tiene 6 bytes: 2 bytes de límite + 4 bytes de base */

    /* Límite de la GDT = número de entradas × 8 bytes por descriptor */
    kgdtr.limite = GDTSIZE * 8;

    /* Base de la GDT = dirección física 0x0 (GDTBASE)
     * La GDT se cargará en el inicio de la memoria física */
    kgdtr.base = GDTBASE;

    /* Copia la tabla kgdt[] a su dirección física destino (0x0)
     * La GDT debe estar en una dirección conocida por el CPU */
    memcpy((char *) kgdtr.base, (char *) kgdt, kgdtr.limite);

    /* Carga el registro GDTR con la dirección y tamaño de la nueva GDT
     * lgdtl = Load Global Descriptor Table (versión de 32 bits) */
    asm("lgdtl (kgdtr)");

    /* Recarga todos los registros de segmento con los nuevos selectores
     * para que apunten a los descriptores de la GDT recién cargada:
     *   0x10 = selector de datos kernel (índice 2 × 8 = 0x10)
     *   ljmp $0x08, $next = salto lejano que recarga CS con el selector
     *   de código kernel (índice 1 × 8 = 0x08) */
    asm("   movw $0x10, %ax  \n \
            movw %ax, %ds    \n \
            movw %ax, %es    \n \
            movw %ax, %fs    \n \
            movw %ax, %gs    \n \
            ljmp $0x08, $next\n \
            next:            \n");
}
