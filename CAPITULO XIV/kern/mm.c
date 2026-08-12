#include "types.h"

#define __MM__
#include "mm.h"


/*
 * get_page_frame — Recorre el mapa de bits buscando una página física libre,
 * la marca como ocupada en el mapa y devuelve su dirección física.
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
 * init_mm — Configura el mapa de bits de memoria y crea una paginación básica
 * con mapa de identidad para los primeros 4 MB de memoria.
 */
void init_mm(void)
{
	u32 page_addr;
	int i, pg;

	/* Inicialización de todo el mapa de bits como memoria libre */
	for (pg = 0; pg < RAM_MAXPAGE / 8; pg++)
		mem_bitmap[pg] = 0;

	/* Marcar las páginas del núcleo como ocupadas (de 0x0000 a 0x20000) */
	for (pg = PAGE(0x0); pg < PAGE(0x20000); pg++) 
		set_page_frame_used(pg);

	/* Marcar las páginas reservadas por hardware (VGA, BIOS) como ocupadas (0xA0000 a 0x100000) */
	for (pg = PAGE(0xA0000); pg < PAGE(0x100000); pg++) 
		set_page_frame_used(pg);
	

	/* Reservar una página física para el Page Directory y otra para la Page Table 0 */
	pd0 = (u32*) get_page_frame();
	pt0 = (u32*) get_page_frame();

	/* Inicializar el Page Directory del Kernel */
	pd0[0] = (u32) pt0;
	pd0[0] |= 3; /* Presente, Lectura/Escritura, Nivel supervisor */
	for (i = 1; i < 1024; i++)
		pd0[i] = 0;

	/* Inicializar la Page Table 0 del Kernel mapeando las páginas físicas 1:1 */
	page_addr = 0;
	for (pg = 0; pg < 1024; pg++) {
		pt0[pg] = page_addr;
		pt0[pg] |= 3;
		page_addr += 4096;
	}

	/* Cargar el Page Directory en CR3 y habilitar la paginación en CR0 */
	asm("	mov %0, %%eax \n \
		mov %%eax, %%cr3 \n \
		mov %%cr0, %%eax \n \
		or %1, %%eax \n \
		mov %%eax, %%cr0"::"m"(pd0), "i"(PAGING_FLAG));
}

/* 
 * pd_create — Crea y configura un directorio de páginas y tablas de páginas
 * específicas para una tarea según su dirección física y tamaño de código.
 * Parámetros:
 *   code_phys_addr: Dirección física donde reside el código de la tarea.
 *   code_size: Tamaño total en bytes del código de la tarea.
 */
u32* pd_create(u32 * code_phys_addr, unsigned int code_size)
{
	u32 *pd, *pt;
	u32 i, j;
	u32 pages;

	/* Reservar e inicializar página para el Page Directory de la tarea */
	pd = (u32*) get_page_frame();
	for (i = 1; i < 1024; i++)
		pd[i] = 0;

	/* Mapear el espacio de memoria del Kernel (compartido) */
	pd[0] = pd0[0];
	pd[0] |= 3;

	/* Calcular cuántas páginas físicas de usuario se requieren */
	if (code_size % PAGESIZE)
		pages = code_size / PAGESIZE + 1;
	else
		pages = code_size / PAGESIZE;

	/* Mapear las páginas físicas de usuario en el espacio virtual USER_OFFSET (0x40000000) */
	for (i = 0; pages; i++) {
		pt = (u32*) get_page_frame();

		pd[(USER_OFFSET + i * PAGESIZE * 1024) >> 22] = (u32) pt;
		pd[(USER_OFFSET + i * PAGESIZE * 1024) >> 22] |= 7; /* Presente, Lectura/Escritura, Usuario */

		for (j = 0; j < 1024 && pages; j++, pages--) {
			pt[j] = (u32) (code_phys_addr + i * PAGESIZE * 1024 + j * PAGESIZE);
			pt[j] |= 7; /* Presente, Lectura/Escritura, Usuario */
		}
	}

	return pd;
}
