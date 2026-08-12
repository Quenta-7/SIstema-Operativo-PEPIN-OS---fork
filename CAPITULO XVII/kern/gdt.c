/* ============================================================
 * gdt.c — Inicialización de la Tabla Global de Descriptores (GDT)
 * Capítulo XVI — Incluye segmentos para modo protegido y TSS
 * ============================================================ */

#include "types.h" /* Tipos básicos: u8, u16, u32 */
#include "lib.h"   /* memcpy para copiar la GDT */

/* Definiciones propietarias de gdt.c:
 * Las variables kgdtr y kgdt se declaran como extern en gdt.h,
 * pero se DEFINEN (se reserva memoria) aquí y solo aquí */
#define __GDT__
#include "gdt.h"


/*
 * init_gdt_desc — Rellena un descriptor de segmento de la GDT
 * Un descriptor x86 tiene 8 bytes. Codifica base (32 bits), límite (20 bits),
 * byte de acceso (tipo, DPL, presente) y flags (granularidad, tamaño).
 * 'desc' es la dirección lineal del descriptor a inicializar.
 */
void init_gdt_desc(u32 base, u32 limite, u8 acces, u8 other,
		   struct gdtdesc *desc)
{
	desc->lim0_15 = (limite & 0xffff);           /* Bits 0-15 del límite del segmento */
	desc->base0_15 = (base & 0xffff);            /* Bits 0-15 de la dirección base */
	desc->base16_23 = (base & 0xff0000) >> 16;   /* Bits 16-23 de la base */
	desc->acces = acces;                         /* Byte de acceso: DPL, tipo (cód/datos), presente */
	desc->lim16_19 = (limite & 0xf0000) >> 16;   /* Bits 16-19 del límite (4 bits altos) */
	desc->other = (other & 0xf);                 /* Flags: G (granularidad) y D/B (tamaño 32 bits) */
	desc->base24_31 = (base & 0xff000000) >> 24; /* Bits 24-31 de la base */
	return;
}

/*
 * init_gdt — Inicializa la GDT después de cargar el kernel.
 * Ya existía una GDT del bootloader, pero esta nueva define los segmentos correctos.
 */
void init_gdt(void)
{
	/* Configura el TSS (Task State Segment):
	 * La CPU lo lee automáticamente al recibir una interrupción desde ring 3
	 * para saber a qué pila kernel cambiar */
	default_tss.debug_flag = 0x00; /* Sin trampa de depuración */
	default_tss.io_map = 0x00;     /* Sin mapa de permisos de E/S (kernel controla todo) */
	default_tss.esp0 = 0x1FFF0;   /* Pila kernel inicial: 0x1FFF0 = 128 KB - 16 bytes */
	default_tss.ss0 = 0x18;       /* Selector pila kernel: 0x18 = entrada 3 GDT ×8, ring 0 */

	/* Inicialización de los descriptores de segmento */
	/* [0] Descriptor nulo — requerido por la arquitectura x86 */
	init_gdt_desc(0x0, 0x0, 0x0, 0x0, &kgdt[0]);
	/* [1] Código kernel: base=0x0, límite=4 GB, DPL=0 (ring 0)
	 * acces=0x9B: P=1,DPL=0,S=1,tipo=código ejecutable+legible
	 * other=0x0D: G=1 (páginas), D=1 (32 bits) → límite real = 4 GB */
	init_gdt_desc(0x0, 0xFFFFF, 0x9B, 0x0D, &kgdt[1]);	/* código del kernel */
	/* [2] Datos kernel: acces=0x93: P=1,DPL=0,S=1,tipo=datos+escritura */
	init_gdt_desc(0x0, 0xFFFFF, 0x93, 0x0D, &kgdt[2]);	/* datos del kernel */
	/* [3] Pila kernel: acces=0x97: P=1,DPL=0,S=1,tipo=datos+escritura+expand-down */
	init_gdt_desc(0x0, 0x0, 0x97, 0x0D, &kgdt[3]);		/* pila del kernel */

	/* [4] Código usuario (ring 3): base=0x0, límite=4 GB
	 * acces=0xFF: P=1,DPL=3 (ring 3),S=1,tipo=código ejecutable+legible */
	init_gdt_desc(0x0, 0xFFFFF, 0xFF, 0x0D, &kgdt[4]);	/* código de usuario */
	/* [5] Datos usuario (ring 3): acces=0xF3: P=1,DPL=3,S=1,tipo=datos+escritura */
	init_gdt_desc(0x0, 0xFFFFF, 0xF3, 0x0D, &kgdt[5]);	/* datos de usuario */
	/* [6] Pila usuario (ring 3): acces=0xF7: P=1,DPL=3,S=1,tipo=datos+escritura+expand-down */
	init_gdt_desc(0x0, 0x0, 0xF7, 0x0D, &kgdt[6]);		/* pila de usuario */

	/* [7] Descriptor del TSS:
	 * base = dirección de default_tss en memoria
	 * límite = 0x67 (103 bytes = tamaño mínimo de un TSS de 32 bits)
	 * acces = 0xE9: P=1,DPL=3,tipo=TSS disponible de 32 bits */
	init_gdt_desc((u32) & default_tss, 0x67, 0xE9, 0x00, &kgdt[7]);	/* descriptor del TSS */

	/* Inicialización de la estructura para el registro GDTR */
	kgdtr.limite = GDTSIZE * 8; /* Límite GDTR = número de entradas × 8 bytes por descriptor */
	kgdtr.base = GDTBASE;       /* Base GDTR = dirección física 0x0 donde reside la GDT */

	/* Copia de la GDT a su dirección física de destino */
	memcpy((char *) kgdtr.base, (char *) kgdt, kgdtr.limite);

	/* Carga del registro GDTR con la nueva GDT */
	asm("lgdtl (kgdtr)");

	/* Inicialización de los segmentos — recarga los registros de segmento con los nuevos selectores:
	 * 0x10 = selector datos kernel (entrada 2 × 8 = 0x10)
	 * ljmp $0x08 recarga CS con selector de código kernel (entrada 1 × 8 = 0x08) */
	asm("   movw $0x10, %ax	\n \
            movw %ax, %ds	\n \
            movw %ax, %es	\n \
            movw %ax, %fs	\n \
            movw %ax, %gs	\n \
            ljmp $0x08, $next	\n \
            next:		\n");
}
