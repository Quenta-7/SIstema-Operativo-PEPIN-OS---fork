#include "types.h"


#define __MM__
#include "mm.h"


/*
 * get_page_frame — Recorre el bitmap de memoria buscando una página física libre,
 * la marca como utilizada y retorna su dirección física de inicio.
 */
char* get_page_frame(void)
{
	int byte, bit;
	int page = -1;

	/* Buscar un bit en 0 en el bitmap de páginas físicas */
	for (byte = 0; byte < RAM_MAXPAGE / 8; byte++)
		if (mem_bitmap[byte] != 0xFF)
			for (bit = 0; bit < 8; bit++)
				if (!(mem_bitmap[byte] & (1 << bit))) {
					page = 8 * byte + bit;
					set_page_frame_used(page);          /* Marcar la página como usada */
					return (char *) (page * PAGESIZE);  /* Retornar la dirección física de la página */
				}
	return (char *) -1; /* Retornar -1 si no hay memoria física libre */
}

/* 
 * init_mm — Inicializa el bitmap de memoria y crea el Directorio de Páginas del kernel.
 * Configura un mapeo de identidad (vaddr = paddr) sobre el primer bloque de 4 MB.
 */
void init_mm(u32 high_mem)
{
	u32 page_addr;
	int i, pg, pg_limit;

	/* Cantidad teórica de páginas disponibles según la RAM extendida reportada por GRUB */
	pg_limit = (high_mem * 1024) / PAGESIZE;

	/* Inicialización de todo el bitmap de páginas físicas a 0 (todas libres) */
	for (pg = 0; pg < RAM_MAXPAGE / 8; pg++)
		mem_bitmap[pg] = 0;

	/* Marcar como no disponibles las páginas que superen la RAM física del sistema */
	for (pg = pg_limit / 8; pg < RAM_MAXPAGE / 8; pg++)
		mem_bitmap[pg] = ~0;

	/* Reservar la página 0 (donde residen las estructuras críticas IDT y GDT) */
	set_page_frame_used(0);

	/* Reservar las páginas correspondientes al núcleo (del 1 MB al 2 MB) */
	for (pg = PAGE(0x100000); pg < PAGE(0x200000); pg++) 
		set_page_frame_used(pg);

	/* Reservar las páginas correspondientes al hardware de E/S y video (0xA0000 a 0x100000) */
	for (pg = PAGE(0xA0000); pg < PAGE(0x100000); pg++) 
		set_page_frame_used(pg);


	/* Solicitar una página física para el Directorio de Páginas y otra para la Tabla de Páginas 0 */
	pd0 = (u32*) get_page_frame();
	pt0 = (u32*) get_page_frame();

	/* Inicialización del Directorio de Páginas (pd0[0] apunta a pt0) */
	pd0[0] = (u32) pt0;
	pd0[0] |= 3; /* Presente, lectura y escritura */
	for (i = 1; i < 1024; i++)
		pd0[i] = 0;

	/* Inicialización de la Tabla de Páginas 0 (mapeo de identidad 1:1 de 0 a 4 MB) */
	page_addr = 0;
	for (pg = 0; pg < 1024; pg++) {
		pt0[pg] = page_addr;
		pt0[pg] |= 3; /* Presente, lectura y escritura */
		page_addr += 4096;
	}

	/* Cargar CR3 con el directorio del kernel y habilitar el bit PG de paginación en CR0 */
	asm("	mov %0, %%eax \n \
		mov %%eax, %%cr3 \n \
		mov %%cr0, %%eax \n \
		or %1, %%eax \n \
		mov %%eax, %%cr0"::"m"(pd0), "i"(PAGING_FLAG));
}

/* 
 * pd_create — Crea un espacio de memoria para una tarea de usuario.
 * code_phys_addr: Dirección física donde reside el código de la tarea.
 * code_size: Tamaño del código en bytes.
 * Retorna la dirección del nuevo Directorio de Páginas de la tarea.
 */
u32* pd_create(u32 * code_phys_addr, unsigned int code_size)
{
	u32 *pd, *pt;
	u32 i, j;
	u32 pages;

	/* Solicitar e inicializar una página para el Directorio de Páginas de la tarea */
	pd = (u32*) get_page_frame();
	for (i = 1; i < 1024; i++)
		pd[i] = 0;

	/* Copiar la entrada del espacio del kernel (primeros 4 MB) para que sea accesible */
	pd[0] = pd0[0];
	pd[0] |= 3;

	/* Calcular el número de páginas físicas necesarias para alojar el código */
	if (code_size % PAGESIZE)
		pages = code_size / PAGESIZE + 1;
	else
		pages = code_size / PAGESIZE;

	/* Crear y enlazar las Tablas de Páginas necesarias a partir del desplazamiento USER_OFFSET (0x40000000) */
	for (i = 0; pages; i++) {
		pt = (u32*) get_page_frame();

		pd[(USER_OFFSET + i * PAGESIZE * 1024) >> 22] = (u32) pt;
		pd[(USER_OFFSET + i * PAGESIZE * 1024) >> 22] |= 7; /* Presente, lectura/escritura, privilegios de usuario */

		for (j = 0; j < 1024 && pages; j++, pages--) {
			pt[j] = (u32) (code_phys_addr + i * PAGESIZE * 1024 + j * PAGESIZE);
			pt[j] |= 7; /* Privilegios de usuario para la página */
		}
	}

	return pd;
}
