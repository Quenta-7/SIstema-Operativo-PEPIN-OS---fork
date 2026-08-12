/* idt.h - Estructuras y constantes de la Tabla de Descriptores de Interrupción (IDT) */

#define IDTBASE  0x800		/* Dirección física de destino donde residirá la IDT */
#define IDTSIZE  0xFF		/* Número máximo de descriptores permitidos (255) */

#define INTGATE  0x8E00		/* Atributo de compuerta de interrupción (deshabilita interrupts al entrar) */
#define TRAPGATE 0xEF00		/* Atributo de compuerta de trampa (usado para llamadas al sistema, permite interrupts) */

/* Descriptor de compuerta IDT (8 bytes) */
struct idtdesc {
	u16 offset0_15;   /* Bits 0-15 del desplazamiento de la rutina */
	u16 select;        /* Selector de segmento de código (0x08) */
	u16 type;          /* Tipo de compuerta, privilegios DPL y bits de presencia */
	u16 offset16_31;  /* Bits 16-31 del desplazamiento de la rutina */
} __attribute__ ((packed));

/* Estructura para el registro especial IDTR de la CPU */
struct idtr {
	u16 limite;       /* Tamaño total de la IDT en bytes menos 1 */
	u32 base;         /* Dirección lineal física de inicio de la IDT */
} __attribute__ ((packed));

#ifdef __IDT__
	struct idtr kidtr;                   /* Registro IDTR global */
	struct idtdesc kidt[IDTSIZE];        /* Tabla IDT física */
#else
	extern struct idtr kidtr;
	extern struct idtdesc kidt[];
#endif

void init_idt_desc(u16, u32, u16, struct idtdesc *);
void init_idt(void);
