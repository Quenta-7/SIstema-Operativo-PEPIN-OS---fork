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
 * pd_create_task1 — Crea y configura un directorio de páginas para una nueva tarea
 * mapeando su código/datos de usuario e incluyendo el mapeo del espacio del kernel.
 */
u32 *pd_create_task1(void)
{
	u32 *pd, *pt;
	u32 i;

	/* Reservar e inicializar página para el Page Directory de la tarea */
	pd = (u32*) get_page_frame();
	for (i = 0; i < 1024; i++)
		pd[i] = 0;

	/* Reservar e inicializar página para la Page Table de la tarea */
	pt = (u32*) get_page_frame();
	for (i = 0; i < 1024; i++)
		pt[i] = 0;

	/* Mapear el espacio de memoria del Kernel (compartido) */
	pd[0] = pd0[0];
	pd[0] |= 3;

	/* Mapear el espacio de usuario (código/datos) a USER_OFFSET (0x40000000) */
	pd[USER_OFFSET >> 22] = (u32) pt;
	pd[USER_OFFSET >> 22] |= 7; /* Presente, Lectura/Escritura, Usuario (Ring 3) */

	/* Mapear la primera página virtual de usuario a la dirección física 0x100000 */
	pt[0] = 0x100000;
	pt[0] |= 7;

	return pd;
}
