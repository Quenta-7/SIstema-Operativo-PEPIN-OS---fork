#include "types.h"
#include "lib.h"

#define __GDT__
#include "gdt.h"


/*
 * init_gdt_desc — Inicializa un descriptor de segmento en la GDT o LDT.
 * 'desc' es la dirección de memoria del descriptor que se desea configurar.
 * Rellena los campos divididos del formato de descriptor x86 de 8 bytes (base, límite, acceso, flags).
 */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other,
		   struct gdtdesc *desc)
{
	desc->lim0_15 = (limite & 0xffff);           /* Bits 0-15 del límite */
	desc->base0_15 = (base & 0xffff);            /* Bits 0-15 de la base */
	desc->base16_23 = (base & 0xff0000) >> 16;   /* Bits 16-23 de la base */
	desc->acces = acces;                         /* Bytes de acceso (permisos y tipo de segmento) */
	desc->lim16_19 = (limite & 0xf0000) >> 16;   /* Bits 16-19 del límite */
	desc->other = (other & 0xf);                 /* Banderas G (granularidad) y D/B (tamaño) */
	desc->base24_31 = (base & 0xff000000) >> 24; /* Bits 24-31 de la base */
	return;
}

/*
 * init_gdt — Esta función inicializa la GDT definitiva después de que el kernel
 * sea cargado en memoria. Sobrescribe la GDT temporal que había configurado el bootloader.
 */
void init_gdt(void)
{

	default_tss.debug_flag = 0x00;
	default_tss.io_map = 0x00;
	default_tss.esp0 = 0x20000; /* Pila del kernel en Ring 0 */
	default_tss.ss0 = 0x18;     /* Selector de datos/pila del kernel (entrada 3 de la GDT) */

	/* inicialisation des descripteurs de segment — Inicialización de los descriptores de la GDT: */
	init_gdt_desc(0x0, 0x0, 0x0, 0x0, &kgdt[0]);
	init_gdt_desc(0x0, 0xFFFFF, 0x9B, 0x0D, &kgdt[1]);	/* code */
	init_gdt_desc(0x0, 0xFFFFF, 0x93, 0x0D, &kgdt[2]);	/* data */
	init_gdt_desc(0x0, 0x0, 0x97, 0x0D, &kgdt[3]);		/* stack */

	init_gdt_desc(0x0, 0xFFFFF, 0xFF, 0x0D, &kgdt[4]);	/* ucode */
	init_gdt_desc(0x0, 0xFFFFF, 0xF3, 0x0D, &kgdt[5]);	/* udata */
	init_gdt_desc(0x0, 0x0, 0xF7, 0x0D, &kgdt[6]);		/* ustack */

	init_gdt_desc((u32) & default_tss, 0x67, 0xE9, 0x00, &kgdt[7]);	/* descripteur de tss */

	/* initialisation de la structure pour GDTR — Configurar el puntero GDTR */
	kgdtr.limite = GDTSIZE * 8;
	kgdtr.base = GDTBASE;

	/* recopie de la GDT a son adresse — Copiar la tabla estructurada en memoria local a su dirección final (GDTBASE) */
	memcpy((char *) kgdtr.base, (char *) kgdt, kgdtr.limite);

	/* chargement du registre GDTR — Cargar el registro GDTR con la nueva tabla */
	asm("lgdtl (kgdtr)");

	/* initialisation des segments — Reinicializar selectores de datos y CS */
	asm("   movw $0x10, %ax	\n \
            movw %ax, %ds	\n \
            movw %ax, %es	\n \
            movw %ax, %fs	\n \
            movw %ax, %gs	\n \
            ljmp $0x08, $next	\n \
            next:		\n");
}
