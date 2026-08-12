/* gdt.h - Estructuras y constantes de la Tabla de Descriptores Globales (GDT) */

#define GDTBASE    0x0		/* Dirección física de destino donde residirá la GDT */
#define GDTSIZE    0xFF		/* Número máximo de descriptores permitidos (255) */

/* Descriptor de segmento (8 bytes) */
struct gdtdesc {
	u16 lim0_15;       /* Bits 0-15 del límite del segmento */
	u16 base0_15;      /* Bits 0-15 de la dirección base */
	u8 base16_23;      /* Bits 16-23 de la dirección base */
	u8 acces;          /* Byte de acceso: tipo, nivel de privilegio (DPL), presente */
	u8 lim16_19:4;     /* Bits 16-19 del límite del segmento */
	u8 other:4;        /* Flags adicionales (granularidad G, tamaño D/B, etc.) */
	u8 base24_31;      /* Bits 24-31 de la dirección base */
} __attribute__ ((packed));

/* Estructura para el registro especial GDTR */
struct gdtr {
	u16 limite;        /* Tamaño total de la GDT en bytes menos 1 */
	u32 base;          /* Dirección física de inicio de la GDT */
} __attribute__ ((packed));

/* Estructura del Segmento de Estado de Tarea (TSS) de 32 bits */
struct tss {
	u16 previous_task, __previous_task_unused;
	u32 esp0;          /* Pila de Ring 0 (SS0:ESP0) usada cuando ocurre una interrupción en Ring 3 */
	u16 ss0, __ss0_unused;
	u32 esp1;
	u16 ss1, __ss1_unused;
	u32 esp2;
	u16 ss2, __ss2_unused;
	u32 cr3;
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
	struct tss default_tss;         /* TSS por defecto para el cambio de privilegios */
	struct gdtdesc kgdt[GDTSIZE];	/* GDT física del kernel */
	struct gdtr kgdtr;		        /* Registro GDTR */
#else
	extern struct tss default_tss;
	extern struct gdtdesc kgdt[];
	extern struct gdtr kgdtr;
#endif

void init_gdt_desc(u32, u32, u8, u8, struct gdtdesc *);
void init_gdt(void);
