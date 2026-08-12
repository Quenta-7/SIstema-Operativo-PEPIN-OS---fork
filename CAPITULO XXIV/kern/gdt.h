/* gdt.h — Definición de la Tabla Global de Descriptores (GDT).
   Define las estructuras de datos del modo protegido: los descriptores de
   segmento (gdtdesc), el registro que los apunta (gdtr) y la "Task State
   Segment" (tss) usada para conmutar entre tareas. */

/* Descripteur de segment */
struct gdtdesc {		/* Descriptor de 8 bytes que define un segmento: */
	u16 lim0_15;					/* Límite (tamaño-1), por 16 bits bajos. */
	u16 base0_15;				/* Base del segmento, bits 0 a 15. */
	u8 base16_23;				/* Base, bits 16 a 23. */
	u8 acces;					/* Bytes de acceso: presente, privilegios, tipo ciija. */
	u8 lim16_19:4;				/* Bits 16..19 del límite. */
	u8 other:4;					/* Bits sueltos (flags: granularidad, lenguaje, etc.). */
	u8 base24_31;				/* Base, bits 24 a 31. */
} __attribute__ ((packed));		/* Empaquetado: sin relleno, tal cual en memoria. */

/* Registro GDTR */
struct gdtr {					/* Estructura que se carga con lgdt: */
	u16 limite;					/* límite = tamaño de la GDT -1. */
	u32 base;					/* dirección lineal donde está la GDT. */
} __attribute__ ((packed));

struct tss {					/* Task State Segment: estado del procesador */
	u16 previous_task, __previous_task_unused;	/* puntero la tarea anterior (no usado). */
	u32 esp0;					/* pila del nivel 0 (núcleo). */
	u16 ss0, __ss0_unused;			/* segmento de pila de nivel 0. */
	u32 esp1;					/* pila del nivel 1 (no usado). */
	u16 ss1, __ss1_unused;
	u32 esp2;					/* pila del nivel 2 (no usado). */
	u16 ss2, __ss2_unused;
	u32 cr3;					/* directorio de páginas de la tarea. */
	u32 eip, eflags, eax, ecx, edx, ebx, esp, ebp, esi, edi;	/* registros del procesador. */
	u16 es, __es_unused;			/* segmentos y sus reservas. */
	u16 cs, __cs_unused;
	u16 ss, __ss_unused;
	u16 ds, __ds_unused;
	u16 fs, __fs_unused;
	u16 gs, __gs_unused;
	u16 ldt_selector, __ldt_sel_unused;	/* selector de LDT (no usado). */
	u16 debug_flag, io_map;			/* flags de depuración y mapa de E/S. */
} __attribute__ ((packed));

#ifdef __GDT__				/* Si nos incluye gdt.c (definiciones): */
	struct gdtdesc kgdt[GDTSIZE];	/* GDT */	/* tabla real de descriptores. */
	struct gdtr kgdtr;		/* GDTR */	/* registro GDTR. */
	struct tss default_tss;				/* TSS por defecto. */
#else
	extern struct gdtdesc kgdt[];			/* Declaración extern para el resto. */
	extern struct gdtr kgdtr;
	extern struct tss default_tss;
#endif

void init_gdt_desc(u32, u32, u8, u8, struct gdtdesc *);	/* Rellena un descriptor de segment. */
void init_gdt(void);			/* Construye y carga la GDT. */