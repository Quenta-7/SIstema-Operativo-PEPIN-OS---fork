
#define GDTBASE    0x0		/* Dirección física donde debe residir la GDT */
#define GDTSIZE    0xFF		/* Número máximo de descriptores admitidos en la tabla */

/* Descriptor de segmento (8 bytes) */
struct gdtdesc {
	u16 lim0_15;
	u16 base0_15;
	u8 base16_23;
	u8 acces;
	u8 lim16_19:4;
	u8 other:4;
	u8 base24_31;
} __attribute__ ((packed));

/* Registro GDTR */
struct gdtr {
	u16 limite;
	u32 base;
} __attribute__ ((packed));

/* Estructura del Task State Segment (TSS) de Intel 32 bits */
struct tss {
	u16 previous_task, __previous_task_unused;
	u32 esp0;                       /* Pila kernel para Ring 0 */
	u16 ss0, __ss0_unused;          /* Segmento de pila kernel */
	u32 esp1;
	u16 ss1, __ss1_unused;
	u32 esp2;
	u16 ss2, __ss2_unused;
	u32 cr3;                        /* Registro de directorio de páginas (para tareas de hardware si se usan) */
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
	struct gdtdesc kgdt[GDTSIZE];	/* Tabla GDT global */
	struct gdtr kgdtr;		/* Variable para el registro GDTR */
	struct tss default_tss;         /* TSS por defecto para el cambio de pila */
#else
	extern struct gdtdesc kgdt[];
	extern struct gdtr kgdtr;
	extern struct tss default_tss;
#endif

void init_gdt_desc(u32, u32, u8, u8, struct gdtdesc *);
void init_gdt(void);
