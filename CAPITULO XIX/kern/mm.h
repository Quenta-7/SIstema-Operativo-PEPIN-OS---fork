/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/mm.h
 * Descripción: Gestión de memoria física y virtual (paginación, directorios de
 *              páginas, tablas de páginas y asignación de marcos de página).
 * ==============================================================================
 */

#ifndef __MM_H__
#define __MM_H__

#include "types.h"

/* Constantes de dimensiones de memoria */
#define	PAGESIZE 	4096            /* Tamaño de una página física/virtual (4 KB) */
#define	RAM_MAXSIZE	0x100000000     /* Tamaño máximo teórico de RAM (4 GB) */
#define	RAM_MAXPAGE	0x100000        /* Cantidad máxima de páginas (1048576 páginas) */

/* Dimensiones máximas de las tablas del procesador */
#define IDTSIZE		0xFF	        /* Número máximo de descriptores en la IDT (255) */
#define GDTSIZE		0xFF	        /* Número máximo de descriptores en la GDT (255) */

/* Direcciones físicas fijas para tablas y estructuras base */
#define IDTBASE		0x00000000	/* Dirección física asignada a la IDT */
#define GDTBASE		0x00000800	/* Dirección física asignada a la GDT */

/* Direcciones virtuales y límites del mapa de memoria del Kernel */
#define	KERN_PDIR		0x00001000  /* Ubicación del Directorio de Páginas del Kernel (pd0) */
#define	KERN_STACK		0x0009FFF0  /* Tope de la pila del kernel */
#define	KERN_BASE		0x00100000  /* Base física del kernel cargado en memoria (1 MB) */
#define KERN_PG_HEAP		0x00800000  /* Inicio de la zona de páginas dinámicas del kernel */
#define KERN_PG_HEAP_LIM	0x10000000  /* Límite de la zona de páginas del kernel */
#define KERN_HEAP		0x10000000  /* Inicio del heap asignado para kmalloc */
#define KERN_HEAP_LIM		0x40000000  /* Límite del heap del kernel */

/* Direcciones de offset para espacio de usuario */
#define	USER_OFFSET 		0x40000000  /* Inicio del espacio de memoria de usuario (1 GB) */
#define	USER_STACK 		0xE0000000  /* Dirección base para la pila en espacio de usuario */

/* Macros para descomponer direcciones virtuales en índices de paginación */
#define	VADDR_PD_OFFSET(addr)	(((addr) & 0xFFC00000) >> 22)  /* Índice en el Directorio de Páginas */
#define	VADDR_PT_OFFSET(addr)	(((addr) & 0x003FF000) >> 12)  /* Índice en la Tabla de Páginas */
#define	VADDR_PG_OFFSET(addr)	((addr) & 0x00000FFF)          /* Desplazamiento dentro de la página */
#define PAGE(addr)		((addr) >> 12)                 /* Obtiene el número de marco de página */

/* Banderas de control de paginación en registros CR0 y CR4 */
#define	PAGING_FLAG 	0x80000000	/* Habilita la paginación (CR0 - Bit 31 PG) */
#define PSE_FLAG	0x00000010	/* Habilita páginas de 4 MB (CR4 - Bit 4 PSE) */

/* Banderas de atributos en las entradas de las tablas de páginas (PTE/PDE) */
#define PG_PRESENT	0x00000001	/* Página presente en memoria física */
#define PG_WRITE	0x00000002	/* Lectura / Escritura permitida */
#define PG_USER		0x00000004	/* Acceso en nivel de usuario (Anillo 3) */
#define PG_4MB		0x00000080	/* Tamaño de página de 4 MB */


#ifndef __MM_STRUCT__
#define __MM_STRUCT__

/* Estructura para representar el par dirección virtual y física de una página */
struct page {
	char *v_addr;
	char *p_addr;
};

/* Lista enlazada de páginas asignadas a una tarea o directorio */
struct page_list {
	struct page *page;
	struct page_list *next;
	struct page_list *prev;
};

/* Directorio de páginas asociado a un proceso */
struct page_directory {
	struct page *base;
	struct page_list *pt;
};

/* Área de memoria virtual para gestión de rangos libres o asignados */
struct vm_area {
	char *vm_start;	
	char *vm_end;	/* Excluyente */
	struct vm_area *next;
	struct vm_area *prev;
};

#endif


/* Variables globales de administración de memoria */
#ifdef __MM__
	char *kern_heap;                    /* Puntero al tope del heap del kernel */
	struct vm_area *free_vm;            /* Lista de bloques de memoria virtual libres */
	u32 *pd0 = (u32 *) KERN_PDIR;	    /* Directorio de páginas principal del kernel */
	char *pg0 = (char *) 0;		    /* Primera página de 4 MB del kernel */
	char *pg1 = (char *) 0x400000;	    /* Segunda página de 4 MB del kernel */
	char *pg1_end = (char *) 0x800000;  /* Límite de la segunda página */
	u8 mem_bitmap[RAM_MAXPAGE / 8];	    /* Bitmap de asignación de marcos físicos de página (1 GB) */
#else
	extern char *kern_heap;
	extern struct vm_area *free_vm;
	extern u32 *pd0;
	extern u8 mem_bitmap[];
#endif


/* Macros para marcar y liberar marcos de página en el bitmap de memoria física */
#define set_page_frame_used(page)	mem_bitmap[((u32) page)/8] |= (1 << (((u32) page)%8))
#define release_page_frame(p_addr)	mem_bitmap[((u32) p_addr/PAGESIZE)/8] &= ~(1 << (((u32) p_addr/PAGESIZE)%8))

/* Busca y retorna un marco de página física disponible */
char *get_page_frame(void);

/* Reserva/libera un marco físico y lo mapea en una dirección virtual del heap */
struct page *get_page_from_heap(void);
int release_page_from_heap(char *v_addr);

/* Inicializa el sistema de paginación y estructuras de gestión de memoria */
void init_mm(u32 high_mem);

/* Crea y destruye directorios de páginas para procesos */
struct page_directory *pd_create(void);
int pd_destroy(struct page_directory *pd);

/* Asigna una página física en el espacio virtual del kernel */
int pd0_add_page(char *v_addr, char *p_addr, int flags);

/* Agrega/remueve mapeos de páginas en un directorio de páginas dado */
int pd_add_page(char *v_addr, char *p_addr, int flags, struct page_directory *pd);
int pd_remove_page(char *v_addr);

/* Obtiene la dirección física correspondiente a una dirección virtual dada */
char *get_p_addr(char *v_addr);

#endif /* __MM_H__ */
