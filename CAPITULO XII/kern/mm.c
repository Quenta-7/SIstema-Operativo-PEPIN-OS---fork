/* ============================================================
 * mm.c — Inicialización de la Paginación (Capítulo XII)
 *
 * Implementa paginación simple con mapa identidad (virtual = física)
 * para los primeros 4 MB. No hay bitmap ni asignación dinámica.
 *
 * Constantes:
 *   PAGING_FLAG = 0x80000000 → bit 31 del registro CR0 activa la paginación
 *   PD0_ADDR    = 0x20000    → dirección física del Page Directory (128 KB)
 *   PT0_ADDR    = 0x21000    → dirección física de la Page Table 0  (132 KB)
 * ============================================================ */

#include "types.h"   /* Tipos básicos: u8, u16, u32 */

/* Constantes de paginación */
#define PAGING_FLAG 0x80000000  /* Bit PG del CR0: activa la paginación */
#define PD0_ADDR    0x20000     /* Dirección física del Page Directory del kernel */
#define PT0_ADDR    0x21000     /* Dirección física de la Page Table 0 del kernel */

/* ============================================================
 * init_mm — Crea el mapa de páginas y activa la paginación
 *
 * Crea un mapa identidad: la dirección virtual 0x00000000 → 0x003FFFFF
 * corresponde exactamente a la misma dirección física.
 * Esto cubre los primeros 4 MB de memoria (suficiente para el kernel).
 * ============================================================ */
void init_mm(void)
{
    u32 *pd0;       /* Puntero al Page Directory del kernel en 0x20000 */
    u32 *pt0;       /* Puntero a la Page Table 0 del kernel en 0x21000 */
    u32 page_addr;  /* Dirección física de la página siendo configurada */
    int i;          /* Índice de iteración */

    /* --- Configuración del Page Directory ---
     * El Page Directory tiene 1024 entradas de 4 bytes = 4 KB.
     * Cada entrada cubre 4 MB de espacio virtual.
     * PD0_ADDR = 0x20000: zona de memoria libre después del kernel */
    pd0 = (u32 *) PD0_ADDR;

    /* Entrada 0: apunta a la Page Table 0 con flags Present=1 y Writable=1
     * PT0_ADDR | 3 = 0x21000 | 0x3 = 0x21003
     * bit 0 (P=1): la Page Table está en memoria
     * bit 1 (W=1): se permite escritura */
    pd0[0] = PT0_ADDR;
    pd0[0] |= 3;  /* Establece bits Present y Writable */

    /* Limpia las 1023 entradas restantes del PD (no se usan) */
    for (i = 1; i < 1024; i++)
        pd0[i] = 0;  /* Sin entrada → cualquier acceso genera Page Fault */

    /* --- Configuración de la Page Table 0 ---
     * Cada entrada mapea 4 KB. 1024 entradas × 4 KB = 4 MB.
     * PT0_ADDR = 0x21000: página inmediatamente después del PD */
    pt0 = (u32 *) PT0_ADDR;
    page_addr = 0;  /* Comienza en la dirección física 0x00000000 */

    for (i = 0; i < 1024; i++) {
        pt0[i] = page_addr;  /* Dirección física de esta página */
        pt0[i] |= 3;         /* Present=1 y Writable=1 */
        page_addr += 4096;   /* Siguiente página: +4 KB (0x1000 bytes) */
    }
    /* Resultado del mapa: virtual 0x00000 → física 0x00000
     *                     virtual 0x01000 → física 0x01000
     *                     ...
     *                     virtual 0x3FF000 → física 0x3FF000  */

    /* --- Activar la paginación ---
     * 1. Cargar CR3 con la dirección del Page Directory (0x20000)
     *    CR3 es el Page Directory Base Register: la MMU lo usa para traducir
     * 2. Leer CR0
     * 3. Activar bit 31 (PAGING_FLAG = 0x80000000)
     * 4. Escribir CR0 → paginación activa inmediatamente */
    asm("   mov %0, %%eax    \n \
            mov %%eax, %%cr3 \n \
            mov %%cr0, %%eax \n \
            or %1, %%eax     \n \
            mov %%eax, %%cr0" :: "i"(PD0_ADDR), "i"(PAGING_FLAG));
    /* Desde esta instrucción: todas las direcciones son virtuales.
     * El mapa identidad garantiza que el kernel funcione igual que antes. */
}
