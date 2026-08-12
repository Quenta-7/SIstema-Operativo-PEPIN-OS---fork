/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/gdt.c
 * Descripción: Configuración e inicialización de la Tabla Global de Descriptores
 *              (GDT) y del TSS por defecto para el kernel en espacio de 32 bits.
 * ==============================================================================
 */

#include "types.h"
#include "lib.h"
#include "mm.h"

#define __GDT__
#include "gdt.h"

/*
 * Inicializa un descriptor de segmento de la GDT.
 * 'base': Dirección base del segmento en memoria (32 bits).
 * 'limite': Límite de tamaño del segmento (20 bits).
 * 'acces': Byte de derechos de acceso (Presente, Privilegio, Tipo).
 * 'other': Granularidad (G), tamaño por defecto (D/B) y bits superiores del límite.
 * 'desc': Puntero a la estructura gdtdesc que será rellenada.
 */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other,
		   struct gdtdesc *desc)
{
	desc->lim0_15 = (limite & 0xffff);
	desc->base0_15 = (base & 0xffff);
	desc->base16_23 = (base & 0xff0000) >> 16;
	desc->acces = acces;
	desc->lim16_19 = (limite & 0xf0000) >> 16;
	desc->other = (other & 0xf);
	desc->base24_31 = (base & 0xff000000) >> 24;
	return;
}

/*
 * Inicializa la GDT definitiva del kernel, reemplazando la GDT temporal
 * creada durante la etapa de arranque.
 */
void init_gdt(void)
{
	/* Configurar el TSS por defecto */
	default_tss.debug_flag = 0x00;
	default_tss.io_map = 0x00;
	default_tss.esp0 = 0x1FFF0;     /* Pila del kernel por defecto */
	default_tss.ss0 = 0x18;        /* Selector de segmento de pila del kernel */

	/* Inicializar los descriptores de segmento de la GDT */
	init_gdt_desc(0x0, 0x0, 0x0, 0x0, &kgdt[0]);                          /* Nulo (Obligatorio en x86) */
	init_gdt_desc(0x0, 0xFFFFF, 0x9B, 0x0D, &kgdt[1]);	/* Selector 0x08: Código Kernel (Anillo 0) */
	init_gdt_desc(0x0, 0xFFFFF, 0x93, 0x0D, &kgdt[2]);	/* Selector 0x10: Datos Kernel (Anillo 0) */
	init_gdt_desc(0x0, 0x0, 0x97, 0x0D, &kgdt[3]);		/* Selector 0x18: Pila Kernel (Anillo 0) */

	init_gdt_desc(0x0, 0xFFFFF, 0xFF, 0x0D, &kgdt[4]);	/* Selector 0x23: Código Usuario (Anillo 3) */
	init_gdt_desc(0x0, 0xFFFFF, 0xF3, 0x0D, &kgdt[5]);	/* Selector 0x2B: Datos Usuario (Anillo 3) */
	init_gdt_desc(0x0, 0x0, 0xF7, 0x0D, &kgdt[6]);		/* Selector 0x33: Pila Usuario (Anillo 3) */

	init_gdt_desc((u32) & default_tss, 0x67, 0xE9, 0x00, &kgdt[7]);	/* Selector 0x38: TSS (Task State Segment) */

	/* Configurar la estructura del registro GDTR */
	kgdtr.limite = GDTSIZE * 8;
	kgdtr.base = GDTBASE;

	/* Copiar la GDT completa a la dirección de memoria reservada GDTBASE (0x800) */
	memcpy((char *) kgdtr.base, (char *) kgdt, kgdtr.limite);

	/* Cargar el registro GDTR del procesador */
	asm("lgdtl (kgdtr)");

	/* Recargar los registros de segmento con los nuevos selectores */
	asm("   movw $0x10, %ax	\n \
            movw %ax, %ds	\n \
            movw %ax, %es	\n \
            movw %ax, %fs	\n \
            movw %ax, %gs	\n \
            ljmp $0x08, $next	\n \
            next:		\n");
}
