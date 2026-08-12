#include "types.h"
#include "lib.h"

#define __GDT__
#include "gdt.h"


/*
 * init_gdt_desc — Inicializa un descriptor de segmento ubicado en la GDT.
 * desc: Dirección del descriptor a inicializar.
 */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other,
		   struct gdtdesc *desc)
{
	desc->lim0_15 = (limite & 0xffff);            /* Bits 0-15 del límite del segmento */
	desc->base0_15 = (base & 0xffff);             /* Bits 0-15 de la dirección base */
	desc->base16_23 = (base & 0xff0000) >> 16;    /* Bits 16-23 de la dirección base */
	desc->acces = acces;                          /* Derechos de acceso / Privilegios */
	desc->lim16_19 = (limite & 0xf0000) >> 16;    /* Bits 16-19 del límite */
	desc->other = (other & 0xf);                  /* Banderas de tamaño y granularidad */
	desc->base24_31 = (base & 0xff000000) >> 24;  /* Bits 24-31 de la dirección base */
	return;
}

/*
 * init_gdt — Inicializa la GDT una vez cargado el kernel en memoria.
 * Define segmentos para kernel, usuario y el descriptor de TSS.
 */
void init_gdt(void)
{
	/* Configurar el TSS inicial por defecto */
	default_tss.debug_flag = 0x00;
	default_tss.io_map = 0x00;
	default_tss.esp0 = 0x20000;    /* Pila de Ring 0 */
	default_tss.ss0 = 0x18;       /* Selector de pila de Ring 0 (entrada 3) */

	/* Inicialización de los descriptores de la GDT */
	init_gdt_desc(0x0, 0x0, 0x0, 0x0, &kgdt[0]);                          /* [0] Descriptor nulo */
	init_gdt_desc(0x0, 0xFFFFF, 0x9B, 0x0D, &kgdt[1]);	/* [1] Código Kernel */
	init_gdt_desc(0x0, 0xFFFFF, 0x93, 0x0D, &kgdt[2]);	/* [2] Datos Kernel */
	init_gdt_desc(0x0, 0x0, 0x97, 0x0D, &kgdt[3]);		/* [3] Pila Kernel (expand-down) */

	init_gdt_desc(0x0, 0xFFFFF, 0xFF, 0x0D, &kgdt[4]);	/* [4] Código Usuario (DPL=3) */
	init_gdt_desc(0x0, 0xFFFFF, 0xF3, 0x0D, &kgdt[5]);	/* [5] Datos Usuario (DPL=3) */
	init_gdt_desc(0x0, 0x0, 0xF7, 0x0D, &kgdt[6]);		/* [6] Pila Usuario (DPL=3) */

	/* [7] Descriptor de TSS */
	init_gdt_desc((u32) & default_tss, 0x67, 0xE9, 0x00, &kgdt[7]);

	/* Configurar el puntero de registro GDTR */
	kgdtr.limite = GDTSIZE * 8;
	kgdtr.base = GDTBASE;

	/* Copiar la GDT local estructurada a su dirección de destino física (0x0) */
	memcpy((char *) kgdtr.base, (char *) kgdt, kgdtr.limite);

	/* Cargar el registro GDTR */
	asm("lgdtl (kgdtr)");

	/* Recargar todos los registros de segmento con los nuevos selectores */
	asm("   movw $0x10, %ax	\n \
            movw %ax, %ds	\n \
            movw %ax, %es	\n \
            movw %ax, %fs	\n \
            movw %ax, %gs	\n \
            ljmp $0x08, $next	\n \
            next:		\n");
}
