/* gdt.c — Carga de la Global Descriptor Table (GDT).
 * Tras el arranque existe una GDT provisional puesta por el sector de boot;
 * aquí el núcleo construye y activa la suya (segmentos núcleo+usuario y un TSS). */

#include "types.h"		/* tipos de base (u8, u16, u32). */
#include "lib.h"			/* memcpy. */
#include "mm.h"			/* GDTSIZE y GDTBASE (aquí se aloja la GDT). */

#define __GDT__				/* Activa la rama __GDT__ de gdt.h para definir aquí
					   las variable globals kgdt, kgdtr y default_tss. */
#include "gdt.h"


/*
 * 'init_desc' lit initialise un descripteur de segment situe en gdt ou en ldt.
 * 'desc' est l'adresse lineaire du descripteur à initialiser.
 * Rellena un descriptor de 8 bytes con la base, el límite y los flags dados.
 */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other,
		   struct gdtdesc * desc)
{
	desc->lim0_15 = (limite & 0xffff);	/* 16 bits bajos del límite. */
	desc->base0_15 = (base & 0xffff);	/* 16 bits bajos de la base. */
	desc->base16_23 = (base & 0xff0000) >> 16;	/* bits 16..23 de la base. */
	desc->acces = acces;		/* byte de acceso (presente, DPL, tipo).. */
	desc->lim16_19 = (limite & 0xf0000) >> 16;	/* bits 16..19 del límite. */
	desc->other = (other & 0xf);	/* flags de granularidad y tamaño. */
	desc->base24_31 = (base & 0xff000000) >> 24;	/* bits 24..31 de la base. */
	return;
}

/*
 * Cette fonction fonctionne la GDT apreq boot.
 * initialise la GDT après le chargement du kern. Una GDT ya está operativa,
 * pero es la del boot sector y no coincide necesariamente con la que queremos. */
void init_gdt(void)
{

	/* Campos iniciales del TSS para poder cambiar de privilegio a nivel 0. */
	default_tss.debug_flag = 0x00;	/* flag de depuración: desactivado. */
	default_tss.io_map = 0x00;	/* mapa de E/S: vacío. */
	default_tss.esp0 = 0x1FFF0;	/* pila del nivel 0 (núcleo). */
	default_tss.ss0 = 0x18;		/* selector del segmento de pila del núcleo. */

	/* initialisation des descripteurs de segment */
	init_gdt_desc(0x0, 0x0, 0x0, 0x0, &kgdt[0]);	/* Descriptor NULO (exigido) */
	init_gdt_desc(0x0, 0xFFFFF, 0x9B, 0x0D, &kgdt[1]);	/* code */	/* código del núcleo (ring 0). */
	init_gdt_desc(0x0, 0xFFFFF, 0x93, 0x0D, &kgdt[2]);	/* data */	/* datos del núcleo (ring 0). */
	init_gdt_desc(0x0, 0x0, 0x97, 0x0D, &kgdt[3]);		/* stack */	/* pila del núcleo (ring 0). */

	init_gdt_desc(0x0, 0xFFFFF, 0xFF, 0x0D, &kgdt[4]);	/* ucode */	/* código de usuario (ring 3). */
	init_gdt_desc(0x0, 0xFFFFF, 0xF3, 0x0D, &kgdt[5]);	/* udata */	/* datos de usuario (ring 3). */
	init_gdt_desc(0x0, 0x0, 0xF7, 0x0D, &kgdt[6]);		/* ustack */	/* pila de usuario (ring 3). */

	init_gdt_desc((u32) & default_tss, 0x67, 0xE9, 0x00, &kgdt[7]);	/* descripteur de tss */	/* descriptor del TSS. */

	/* initialisation de la structure pour GDTR */
	kgdtr.limite = GDTSIZE * 8;	/* límite = nº de descriptores × 8 bytes. */
	kgdtr.base = GDTBASE;		/* base = dirección física de la tabla. */

	/* recopie de la GDT a son adresse */
	memcpy((char *) kgdtr.base, (char *) kgdt, kgdtr.limite);	/* copia GDT a su dirección base. */

	/* chargement du registre GDTR */
	asm("lgdtl (kgdtr)");		/* instrucción lgdt: carga el GDTR y activa la nueva tabla. */

	/* initialisation des segments */
	asm("   movw $0x10, %ax	\n \
	    movw %ax, %ds	\n \
	    movw %ax, %es	\n \
	    movw %ax, %fs	\n \
	    movw %ax, %gs	\n \
	    ljmp $0x08, $next	\n \
	    next:		\n ");
	/* Recarga los registros de datos con el selector 0x10 (nuevo data del núcleo)
	 * y hace un salto distante al selector 0x08 para tomar el nuevo códigos. */
}