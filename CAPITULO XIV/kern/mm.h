/* mm.h - Cabecera para el Gestor de Memoria y Paginación */

#include "types.h"

#define	PAGESIZE 	4096
#define	RAM_MAXPAGE	0x10000

/* Macros para extraer offsets y partes de direcciones lineales de 32 bits */
#define	VADDR_PD_OFFSET(addr)	((addr) & 0xFFC00000) >> 22
#define	VADDR_PT_OFFSET(addr)	((addr) & 0x003FF000) >> 12
#define	VADDR_PG_OFFSET(addr)	(addr) & 0x00000FFF
#define PAGE(addr)		(addr) >> 12

#define PAGING_FLAG 0x80000000	/* CR0 - bit 31 (habilitar paginación) */
#define USER_OFFSET 0x40000000
#define USER_STACK  0xE0000000

#ifdef __MM__
u32 *pd0;			/* Directorio de páginas del kernel */
u32 *pt0;			/* Tabla de páginas del kernel */
u8 mem_bitmap[RAM_MAXPAGE / 8];	/* Mapa de bits de asignación de páginas físicas (1 GB de RAM) */
#else
extern u32 *pd0;
extern u32 *pt0;
extern u8 mem_bitmap[];
#endif

/* Entrada del Directorio de Páginas (Page Directory Entry - PDE) */
struct pd_entry {
	u32 present:1;
	u32 writable:1;
	u32 user:1;
	u32 pwt:1;
	u32 pcd:1;
	u32 accessed:1;
	u32 _unused:1;
	u32 page_size:1;
	u32 global:1;
	u32 avail:3;

	u32 page_table_base:20;
} __attribute__ ((packed));

/* Entrada de la Tabla de Páginas (Page Table Entry - PTE) */
struct pt_entry {
	u32 present:1;
	u32 writable:1;
	u32 user:1;
	u32 pwt:1;
	u32 pcd:1;
	u32 accessed:1;
	u32 dirty:1;
	u32 pat:1;
	u32 global:1;
	u32 avail:3;

	u32 page_base:20;
} __attribute__ ((packed));


/* Marca una página física como usada / libre en el mapa de bits */
#define set_page_frame_used(page)	mem_bitmap[((u32) page)/8] |= (1 << (((u32) page)%8))
#define release_page_frame(p_addr)	mem_bitmap[((u32) p_addr/PAGESIZE)/8] &= ~(1 << (((u32) p_addr/PAGESIZE)%8))

/* Selecciona una página física libre en el mapa de bits */
char *get_page_frame(void);

/* Initializa las estructuras de datos de gestión de la memoria */
void init_mm(void);

/* Crea un directorio de páginas para una nueva tarea con la base y tamaño de código provistos */
u32* pd_create(u32*, unsigned int);
