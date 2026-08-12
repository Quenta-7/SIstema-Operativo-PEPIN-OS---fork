#include "types.h"


#define __MM__
#include "mm.h"


/*
 * get_page_frame — Busca una página libre en el bitmap de memoria física,
 * la marca como ocupada y devuelve su dirección física.
 */
char* get_page_frame(void)
{
	int byte, bit;
	int page = -1;

	for (byte = 0; byte < RAM_MAXPAGE / 8; byte++)
		if (mem_bitmap[byte] != 0xFF)
			for (bit = 0; bit < 8; bit++)
				if (!(mem_bitmap[byte] & (1 << bit))) {
					page = 8 * byte + bit;
					set_page_frame_used(page);
					return (char *) (page * PAGESIZE);
				}
	return (char *) -1;
}

/* 
 * init_mm — Inicializa el bitmap de memoria física y el directorio de páginas.
 * Configura un mapeo de identidad (vaddr = paddr) para los primeros 4 MB.
 */
void init_mm(void)
{
	u32 page_addr;
	int i, pg;

	/* Inicializar el bitmap de páginas físicas a 0 (todas libres) */
	for (pg = 0; pg < RAM_MAXPAGE / 8; pg++)
		mem_bitmap[pg] = 0;

	/* Reservar páginas para el núcleo (0x0 a 0x20000) */
	for (pg = PAGE(0x0); pg < PAGE(0x20000); pg++) 
		set_page_frame_used(pg);

	/* Reservar páginas para el hardware (0xA0000 a 0x100000) */
	for (pg = PAGE(0xA0000); pg < PAGE(0x100000); pg++) 
		set_page_frame_used(pg);
	

	/* Asignar página para el Directorio de Páginas y la Tabla de Páginas 0 */
	pd0 = (u32*) get_page_frame();
	pt0 = (u32*) get_page_frame();

	/* Inicializar el Directorio de Páginas (pd0[0] apunta a pt0) */
	pd0[0] = (u32) pt0;
	pd0[0] |= 3; /* Presente, lectura y escritura */
	for (i = 1; i < 1024; i++)
		pd0[i] = 0;

	/* Inicializar la Tabla de Páginas 0 (mapeo de identidad 1:1) */
	page_addr = 0;
	for (pg = 0; pg < 1024; pg++) {
		pt0[pg] = page_addr;
		pt0[pg] |= 3;
		page_addr += 4096;
	}

	/* Configurar CR3 con pd0 y activar paginación en el registro CR0 */
	asm("	mov %0, %%eax \n \
		mov %%eax, %%cr3 \n \
		mov %%cr0, %%eax \n \
		or %1, %%eax \n \
		mov %%eax, %%cr0"::"m"(pd0), "i"(PAGING_FLAG));
}

/* 
 * pd_create — Crea un directorio de páginas para un proceso de usuario.
 * code_phys_addr: Dirección física donde reside el código de la tarea.
 * code_size: Tamaño de la tarea en bytes.
 */
u32* pd_create(u32 * code_phys_addr, unsigned int code_size)
{
	u32 *pd, *pt;
	u32 i, j;
	u32 pages;

	/* Asignar e inicializar un Directorio de Páginas para la tarea */
	pd = (u32*) get_page_frame();
	for (i = 1; i < 1024; i++)
		pd[i] = 0;

	/* Mapear el espacio del kernel */
	pd[0] = pd0[0];
	pd[0] |= 3;

	/* Calcular el número de páginas necesarias para el código de usuario */
	if (code_size % PAGESIZE)
		pages = code_size / PAGESIZE + 1;
	else
		pages = code_size / PAGESIZE;

	/* Mapear las tablas de páginas de usuario a partir de USER_OFFSET */
	for (i = 0; pages; i++) {
		pt = (u32*) get_page_frame();

		pd[(USER_OFFSET + i * PAGESIZE * 1024) >> 22] = (u32) pt;
		pd[(USER_OFFSET + i * PAGESIZE * 1024) >> 22] |= 7; /* Presente, lectura/escritura, usuario */

		for (j = 0; j < 1024 && pages; j++, pages--) {
			pt[j] = (u32) (code_phys_addr + i * PAGESIZE * 1024 + j * PAGESIZE);
			pt[j] |= 7;
		}
	}

	return pd;
}
