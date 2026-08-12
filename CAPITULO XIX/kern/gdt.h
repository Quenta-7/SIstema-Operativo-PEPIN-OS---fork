/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/gdt.h
 * Descripción: Estructuras de la Tabla Global de Descriptores (GDT), del registro
 *              GDTR y del TSS (Task State Segment) para la conmutación de contexto.
 * ==============================================================================
 */

#ifndef __GDT_H__
#define __GDT_H__

#include "types.h"

/*
 * Descriptor de segmento de 8 bytes de la GDT.
 */
struct gdtdesc {
	u16 lim0_15;       /* Bits 0-15 del límite del segmento */
	u16 base0_15;      /* Bits 0-15 de la dirección base */
	u8 base16_23;      /* Bits 16-23 de la dirección base */
	u8 acces;          /* Octeto de acceso (P, DPL, S, Tipo) */
	u8 lim16_19:4;     /* Bits 16-19 del límite del segmento */
	u8 other:4;        /* Banderas de granolaridad, tamaño (G, D/B, L, AVL) */
	u8 base24_31;      /* Bits 24-31 de la dirección base */
} __attribute__ ((packed));

/*
 * Estructura del registro GDTR (cargado con la instrucción lgdt).
 */
struct gdtr {
	u16 limite;        /* Tamaño límite de la GDT en bytes menos 1 */
	u32 base;          /* Dirección de memoria física donde se ubica la GDT */
} __attribute__ ((packed));

/*
 * Estructura TSS (Task State Segment).
 * Utilizada por el procesador x86 para almacenar el estado de los registros
 * en cambios de nivel de privilegio (ej. cambio a anillo 0 en interrupciones).
 */
struct tss {
	u16 previous_task, __previous_task_unused;
	u32 esp0;                                   /* Pila del kernel en Anillo 0 */
	u16 ss0, __ss0_unused;                      /* Selector de pila en Anillo 0 */
	u32 esp1;
	u16 ss1, __ss1_unused;
	u32 esp2;
	u16 ss2, __ss2_unused;
	u32 cr3;                                    /* Registro de directorio de páginas */
	u32 eip, eflags, eax, ecx, edx, ebx, esp, ebp, esi, edi;
	u16 es, __es_unused;
	u16 cs, __cs_unused;
	u16 ss, __ss_unused;
	u16 ds, __ds_unused;
	u16 fs, __fs_unused;
	u16 gs, __gs_unused;
	u16 ldt_selector, __ldt_sel_unused;
	u16 debug_flag, io_map;
} __attribute__ ((packed));

#ifdef __GDT__
	struct gdtdesc kgdt[GDTSIZE];	/* GDT global del kernel */
	struct gdtr kgdtr;		/* Registro GDTR */
	struct tss default_tss;        /* TSS por defecto para conmutaciones */
#else
	extern struct gdtdesc kgdt[];
	extern struct gdtr kgdtr;
	extern struct tss default_tss;
#endif

/* Inicializa los campos de un descriptor de la GDT */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other, struct gdtdesc *desc);

/* Inicializa la tabla GDT completa y la carga en el procesador */
void init_gdt(void);

#endif /* __GDT_H__ */
