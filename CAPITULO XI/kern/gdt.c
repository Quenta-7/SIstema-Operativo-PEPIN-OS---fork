#include "types.h"
#include "lib.h"

#define __GDT__
#include "gdt.h"


/*
 * init_gdt_desc — Inicializa un descriptor de segmento en la GDT o LDT.
 * Parámetros:
 *   base: Dirección lineal de inicio del segmento (32 bits).
 *   limite: Límite de tamaño del segmento (20 bits).
 *   acces: Byte de acceso que define el nivel de privilegio (DPL) y el tipo de segmento.
 *   other: Atributos y granularidad adicionales (G, D/B).
 *   desc: Puntero al descriptor en la tabla GDT/LDT.
 */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other,
		   struct gdtdesc *desc)
{
	desc->lim0_15 = (limite & 0xffff);               /* Bits 0-15 del límite */
	desc->base0_15 = (base & 0xffff);                /* Bits 0-15 de la base */
	desc->base16_23 = (base & 0xff0000) >> 16;       /* Bits 16-23 de la base */
	desc->acces = acces;                             /* Byte de acceso (privilegio, tipo, presente) */
	desc->lim16_19 = (limite & 0xf0000) >> 16;       /* Bits 16-19 del límite */
	desc->other = (other & 0xf);                     /* Flags adicionales (granularidad, etc.) */
	desc->base24_31 = (base & 0xff000000) >> 24;     /* Bits 24-31 de la base */
	return;
}

/*
 * init_gdt — Configura y carga la Tabla Global de Descriptores (GDT) en el CPU.
 * Inicializa descriptores para modo kernel (ring 0) y modo usuario (ring 3),
 * así como la estructura del Task State Segment (TSS) para el cambio de privilegios.
 */
void init_gdt(void)
{
	/* Configuración inicial de la estructura TSS por defecto */
	default_tss.debug_flag = 0x00;                   /* Deshabilita trampas de depuración */
	default_tss.io_map = 0x00;                       /* Deshabilita mapa de permisos de E/S */
	default_tss.esp0 = 0x20000;                      /* Pila de kernel para cambios de privilegio (128 KB) */
	default_tss.ss0 = 0x18;                          /* Selector de pila de kernel (índice 3 en GDT) */

	/* inicialisation des descripteurs de segment — Inicialización de segmentos de la GDT */
	init_gdt_desc(0x0, 0x0, 0x0, 0x0, &kgdt[0]);     /* [0] Descriptor nulo obligatorio */
	init_gdt_desc(0x0, 0xFFFFF, 0x9B, 0x0D, &kgdt[1]);	/* [1] Código Kernel: base=0, límite=4GB, ring 0 */
	init_gdt_desc(0x0, 0xFFFFF, 0x93, 0x0D, &kgdt[2]);	/* [2] Datos Kernel: base=0, límite=4GB, ring 0 */
	init_gdt_desc(0x0, 0x0, 0x97, 0x0D, &kgdt[3]);		/* [3] Pila Kernel: base=0, ring 0, expansión descendente */

	init_gdt_desc(0x30000, 0x1, 0xFF, 0x0D, &kgdt[4]);	/* [4] Código Usuario: base=0x30000, límite=4KB, ring 3 */
	init_gdt_desc(0x30000, 0x1, 0xF3, 0x0D, &kgdt[5]);	/* [5] Datos Usuario: base=0x30000, límite=4KB, ring 3 */
	init_gdt_desc(0x0, 0x0, 0xF7, 0x0D, &kgdt[6]);		/* [6] Pila Usuario: base=0, ring 3, expansión descendente */

	init_gdt_desc((u32) & default_tss, 0x67, 0xE9, 0x00, &kgdt[7]);	/* [7] TSS descriptor */

	/* initialisation de la structure pour GDTR — Configura el tamaño y base de la GDT */
	kgdtr.limite = GDTSIZE * 8;
	kgdtr.base = GDTBASE;

	/* recopie de la GDT a son adresse — Copia la tabla GDT a la dirección física 0x0 */
	memcpy((char *) kgdtr.base, (char *) kgdt, kgdtr.limite);

	/* chargement du registre GDTR — Carga el registro GDTR en el procesador */
	asm("lgdtl (kgdtr)");

	/* initialisation des segments — Recarga los registros de segmento con los nuevos selectores */
	asm("   movw $0x10, %ax	\n \
            movw %ax, %ds	\n \
            movw %ax, %es	\n \
            movw %ax, %fs	\n \
            movw %ax, %gs	\n \
            ljmp $0x08, $next	\n \
            next:		\n");
}


