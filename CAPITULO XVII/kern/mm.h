#include "types.h"

#define	PAGESIZE 	4096      /* Tamaño estándar de una página física/virtual en la arquitectura x86 (4 KB) */
#define	RAM_MAXPAGE	0x100000  /* Cantidad máxima de páginas que controla el bitmap (1,048,576 páginas = 4 GB de RAM) */

#define	KERNEL_BASE	0x100000  /* Dirección física de carga inicial del núcleo del sistema operativo en la RAM (1 MB) */

/* Obtiene los 10 bits más significativos de una dirección virtual (bits 22 a 31) para indexar el Directorio de Páginas */
#define	VADDR_PD_OFFSET(addr)	((addr) & 0xFFC00000) >> 22
/* Obtiene los 10 bits intermedios de una dirección virtual (bits 12 a 21) para indexar la Tabla de Páginas */
#define	VADDR_PT_OFFSET(addr)	((addr) & 0x003FF000) >> 12
/* Obtiene los 12 bits menos significativos de una dirección virtual (bits 0 a 11) que indican el desplazamiento dentro de la página */
#define	VADDR_PG_OFFSET(addr)	(addr) & 0x00000FFF
/* Convierte una dirección de memoria en el número secuencial de página correspondiente (desplazando 12 bits a la derecha) */
#define PAGE(addr)		(addr) >> 12

#define PAGING_FLAG 0x80000000	/* Bit 31 del registro de control CR0 (bit PG - Paging), activa la paginación de hardware */
#define USER_OFFSET 0x40000000  /* Dirección virtual de inicio para los procesos de usuario en Ring 3 (1 GB) */
#define USER_STACK  0xE0000000  /* Dirección virtual de inicio para la pila del proceso de usuario (3.5 GB) */

#ifdef __MM__
u32 *pd0;			/* Puntero al Directorio de Páginas principal del kernel (Page Directory 0) */
u32 *pt0;			/* Puntero a la Tabla de Páginas 0 del kernel (mapea de 0 a 4 MB) */
u8 mem_bitmap[RAM_MAXPAGE / 8];	/* Bitmap de asignación de páginas físicas en RAM (1 bit por página, gestiona hasta 4 GB) */
#else
extern u8 mem_bitmap[];
#endif

/* Estructura binaria de una entrada en el Directorio de Páginas (PDE - Page Directory Entry) de Intel x86 de 32 bits */
struct pd_entry {
	u32 present:1;          /* Bit 0: Página presente en memoria física (1=Sí, 0=Fallo de página al acceder) */
	u32 writable:1;         /* Bit 1: Permisos de escritura (1=Lectura y Escritura, 0=Sólo Lectura) */
	u32 user:1;             /* Bit 2: Privilegios de acceso (1=Modo Usuario/Ring 3, 0=Modo Supervisor/Ring 0) */
	u32 pwt:1;              /* Bit 3: Page Write-Through (1=Escritura directa en caché, 0=Escritura diferida) */
	u32 pcd:1;              /* Bit 4: Page Cache Disable (1=Desactiva caché para esta página, 0=Caché activa) */
	u32 accessed:1;         /* Bit 5: Accedida (1=Establecido automáticamente por la CPU cuando se lee/escribe la página) */
	u32 _unused:1;          /* Bit 6: Reservado (no se usa) */
	u32 page_size:1;        /* Bit 7: Tamaño de página (1=Páginas grandes de 4 MB, 0=Páginas normales de 4 KB) */
	u32 global:1;           /* Bit 8: Global (1=Evita que el búfer TLB limpie la traducción en cambios de CR3, requiere habilitar PGE) */
	u32 avail:3;            /* Bits 9-11: Disponibles para uso libre por el programador del sistema operativo */

	u32 page_table_base:20; /* Bits 12-31: Dirección física base de la Tabla de Páginas (alineada a 4 KB, contiene los 20 bits altos) */
} __attribute__ ((packed));

/* Estructura binaria de una entrada en una Tabla de Páginas (PTE - Page Table Entry) de Intel x86 de 32 bits */
struct pt_entry {
	u32 present:1;          /* Bit 0: Marco presente en memoria física (1=Sí, 0=Fallo de página al acceder) */
	u32 writable:1;         /* Bit 1: Permisos de escritura (1=Lectura y Escritura, 0=Sólo Lectura) */
	u32 user:1;             /* Bit 2: Privilegios de acceso (1=Modo Usuario/Ring 3, 0=Modo Supervisor/Ring 0) */
	u32 pwt:1;              /* Bit 3: Page Write-Through (1=Escritura directa en caché, 0=Escritura diferida) */
	u32 pcd:1;              /* Bit 4: Page Cache Disable (1=Desactiva caché para esta página, 0=Caché activa) */
	u32 accessed:1;         /* Bit 5: Accedida (1=Establecido por la CPU tras acceder a la página) */
	u32 dirty:1;            /* Bit 6: Sucia (1=CPU lo activa si se ha realizado una operación de escritura en la página) */
	u32 pat:1;              /* Bit 7: Page Attribute Table (1=Usa PAT, 0=Ignora PAT para esta página) */
	u32 global:1;           /* Bit 8: Global (1=Página no purgada de la caché TLB en cambios de CR3) */
	u32 avail:3;            /* Bits 9-11: Disponibles para uso libre del programador del sistema operativo */

	u32 page_base:20;       /* Bits 12-31: Dirección física del marco de página en la RAM (alineada a 4 KB, contiene los 20 bits altos) */
} __attribute__ ((packed));


/* Macro para marcar una página como usada en el bitmap (establece el bit correspondiente en 1) */
#define set_page_frame_used(page)	mem_bitmap[((u32) page)/8] |= (1 << (((u32) page)%8))
/* Macro para liberar una página en el bitmap (establece el bit correspondiente en 0 a partir de una dirección física) */
#define release_page_frame(p_addr)	mem_bitmap[((u32) p_addr/PAGESIZE)/8] &= ~(1 << (((u32) p_addr/PAGESIZE)%8))

/* Recorre el bitmap, encuentra una página física libre, la reserva y retorna su dirección física de inicio */
char *get_page_frame(void);

/* Inicializa el gestor de memoria, el bitmap y activa la paginación configurando el directorio del kernel (pd0) */
void init_mm(u32);

/* Crea un nuevo directorio de páginas para aislar a una tarea del espacio de usuario */
u32* pd_create(u32*, unsigned int);
