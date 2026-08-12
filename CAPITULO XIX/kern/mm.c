/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/mm.c
 * Descripción: Gestión de memoria física y virtual (bitmap de páginas físicas,
 *              creación de directorios/tablas de páginas x86, mapeos recursivos
 *              y habilitación de paginación en el procesador).
 * ==============================================================================
 */

#include "types.h"
#include "lib.h"
#include "io.h"
#include "process.h"

#define __MM__
#include "mm.h"

#include "kmalloc.h"

/*
 * Recorre el bitmap en busca de una página física libre, la marca como usada
 * y retorna su dirección física.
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
 * Busca una página virtual libre dentro del espacio de direcciones virtuales
 * del kernel y solicita un marco de página física libre para asociarlo.
 */
struct page* get_page_from_heap(void)
{
	struct page *pg;
	struct vm_area *p;
	char *v_addr, *p_addr;

	/* Obtener un marco de página física libre */
	p_addr = get_page_frame();
	if (p_addr < 0) {
		printk ("PANIC: get_page_from_heap(): no page frame available. System halted !\n");
		asm("hlt");
	}

	/* Verificar si existe espacio de memoria virtual libre */
	if (free_vm->vm_end == free_vm->vm_start) {
		printk ("PANIC: get_page_from_heap(): not memory left in page heap. System halted !\n");
		asm("hlt");
	}

	/* Tomar una dirección virtual disponible */
	v_addr = free_vm->vm_start;

	if (free_vm->vm_end - free_vm->vm_start == PAGESIZE) {
		if (free_vm->next) {
			p = free_vm;
			free_vm = free_vm->next;
			free_vm->prev = 0;
			kfree(p);
		}
	}
	else {
		free_vm->vm_start += PAGESIZE;
	}

	/* Actualizar el espacio de direccionamiento del kernel en pd0 */
	pd0_add_page(v_addr, p_addr, 0);

	/* Retornar la estructura de la página */
	pg = (struct page*) kmalloc(sizeof(struct page));
	pg->v_addr = v_addr;
	pg->p_addr = p_addr;

	return pg;
}

/*
 * Libera una página física asociada a una dirección virtual del heap del kernel
 * y actualiza las estructuras de seguimiento.
 */
int release_page_from_heap(char *v_addr)
{
	struct vm_area *p, *to_del, *new_vm_area;
	char *p_addr;

	/* Encontrar el marco de página física asociado a v_addr y liberarlo */
	p_addr = get_p_addr(v_addr);
	if (p_addr) {
		release_page_frame(p_addr);
	}
	else {
		printk("WARNING: release_page_from_heap(): no page frame associated with v_addr %x\n", v_addr);
		return 1;
	}

	/* Quitar la entrada en la tabla de páginas */
	pd_remove_page(v_addr);

	/* Actualizar la lista de direcciones virtuales libres */
	p = free_vm;
	while (p->vm_start < v_addr && p->next)
		p = p->next;

	if (v_addr + PAGESIZE == p->vm_start) {
		p->vm_start = v_addr;
		if (p->prev && p->prev->vm_end == p->vm_start) {
			to_del = p->prev;
			p->vm_start = p->prev->vm_start;
			p->prev = p->prev->prev;
			if (p->prev)
				p->prev->next = p;
			kfree(to_del);
		}
	}
	else if (p->prev && p->prev->vm_end == v_addr) {
		p->prev->vm_end += PAGESIZE;
	}
	else if (v_addr + PAGESIZE < p->vm_start) {
		new_vm_area = (struct vm_area*) kmalloc(sizeof(struct vm_area));
		new_vm_area->vm_start = v_addr;
		new_vm_area->vm_end = v_addr + PAGESIZE;
		new_vm_area->prev = p->prev;
		new_vm_area->next = p;
		p->prev = new_vm_area;
		if (new_vm_area->prev)
			new_vm_area->prev->next = new_vm_area;
	}
	else {
		printk ("PANIC: release_page_from_heap(): corrupted linked list. System halted !\n");
		asm("hlt");
	}

	return 0;
}

/* 
 * Inicializa el bitmap de memoria física, configura el directorio de páginas
 * principal (pd0) con mapeo directo (identity mapping) de los primeros 4 MB y activa
 * la paginación en el procesador activando los bits en CR0 y CR4.
 */
void init_mm(u32 high_mem)
{
	int pg, pg_limit;
	unsigned long i;

	/* Calcular la cantidad de páginas físicas según la memoria informada por GRUB */
	pg_limit = (high_mem * 1024) / PAGESIZE;

	/* Inicializar el bitmap marcando como libres las páginas detectadas */
	for (pg = 0; pg < pg_limit / 8; pg++)
		mem_bitmap[pg] = 0;

	for (pg = pg_limit / 8; pg < RAM_MAXPAGE / 8; pg++)
		mem_bitmap[pg] = 0xFF;

	/* Marcar las páginas del kernel como reservadas/usadas */
	for (pg = PAGE(0x0); pg < PAGE((u32) pg1_end); pg++) {
		set_page_frame_used(pg);
	}

	/* Configurar entradas del directorio de páginas del kernel (páginas grandes de 4 MB) */
	pd0[0] = ((u32) pg0 | (PG_PRESENT | PG_WRITE | PG_4MB));
	pd0[1] = ((u32) pg1 | (PG_PRESENT | PG_WRITE | PG_4MB));
	for (i = 2; i < 1023; i++)
		pd0[i] =
		    ((u32) pg1 + PAGESIZE * i) | (PG_PRESENT | PG_WRITE);

	/* Mapeo espejado de la última entrada (1023) al mismo directorio (Recursive Paging) */
	pd0[1023] = ((u32) pd0 | (PG_PRESENT | PG_WRITE));

	/* Activar el modo paginación cargando CR3, CR4 y activando el bit PG en CR0 */
	asm("	mov %0, %%eax \n \
		mov %%eax, %%cr3 \n \
		mov %%cr4, %%eax \n \
		or %2, %%eax \n \
		mov %%eax, %%cr4 \n \
		mov %%cr0, %%eax \n \
		or %1, %%eax \n \
		mov %%eax, %%cr0"::"m"(pd0), "i"(PAGING_FLAG), "i"(PSE_FLAG));

	/* Inicializar el tope del heap del kernel asignado para kmalloc */
	kern_heap = (char *) KERN_HEAP;
	ksbrk(1);

	/* Inicializar la estructura de rangos de direcciones virtuales libres */
	free_vm = (struct vm_area*) kmalloc(sizeof(struct vm_area));
	free_vm->vm_start = (char*) KERN_PG_HEAP;
	free_vm->vm_end = (char*) KERN_PG_HEAP_LIM;
	free_vm->next = 0;
	free_vm->prev = 0;

	return;
}

/*
 * Crea e inicializa un nuevo directorio de páginas para un proceso de usuario.
 */
struct page_directory *pd_create(void)
{
	struct page_directory *pd;
	u32 *pdir;
	int i;

	/* Reservar una página física para el nuevo Page Directory */
	pd = (struct page_directory *) kmalloc(sizeof(struct page_directory));
	pd->base = get_page_from_heap();

	/* 
	 * Mapear el espacio del kernel (primeras 256 entradas < USER_OFFSET)
	 * compartiéndolas directamente con el pd0 del kernel.
	 */
	pdir = (u32 *) pd->base->v_addr;
	for (i = 0; i < 256; i++)
		pdir[i] = pd0[i];

	/* Limpiar el espacio de usuario (entradas 256 a 1022) */
	for (i = 256; i < 1023; i++)
		pdir[i] = 0;

	/* Mapeo recursivo en la última entrada 1023 */
	pdir[1023] = ((u32) pd->base->p_addr | (PG_PRESENT | PG_WRITE));

	/* Inicializar la lista de tablas de páginas */
	pd->pt = 0;

	return pd;
}

/*
 * Destruye un directorio de páginas liberando todas las páginas asignadas.
 */
int pd_destroy(struct page_directory *pd)
{
	struct page_list *pgh, *oldpgh;

	/* Liberar la página del directorio principal */
	release_page_from_heap(pd->base->v_addr);

	/* Liberar las páginas correspondientes a las tablas */
	pgh = pd->pt;

	while (pgh) {
		release_page_from_heap(pgh->page->v_addr);
		oldpgh = pgh;
		pgh = pgh->next;
		kfree(oldpgh);
	}

	kfree(pd);

	return 1;
}

/* 
 * Mapea una página en el espacio del kernel pd0.
 */
int pd0_add_page(char *v_addr, char *p_addr, int flags)
{
	u32 *pde;
	u32 *pte;

	if (v_addr > (char *) USER_OFFSET) {
		printk("ERROR: pd0_add_page(): %p is not in kernel space !\n", v_addr);
		return 0;
	}

	/* Verificar presencia de la tabla de páginas mediante acceso espejado */
	pde = (u32 *) (0xFFFFF000 | (((u32) v_addr & 0xFFC00000) >> 20));
	if ((*pde & PG_PRESENT) == 0) {
		printk("PANIC: pd0_add_page(): kernel page table not found for v_addr %p. System halted !\n", v_addr);
		asm("hlt");
	}

	/* Modificar la entrada pte de la página */
	pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
	*pte = ((u32) p_addr) | (PG_PRESENT | PG_WRITE | flags);

	return 0;
}

/* 
 * Agrega el mapeo entre una dirección virtual 'v_addr' y una física 'p_addr'
 * en el directorio de páginas especificado.
 */
int pd_add_page(char *v_addr, char *p_addr, int flags, struct page_directory *pd)
{
	u32 *pde;		/* Dirección virtual de la entrada del directorio de páginas */
	u32 *pte;		/* Dirección virtual de la entrada de la tabla de páginas */
	u32 *pt;		/* Dirección virtual de la tabla de páginas */
	struct page *newpg;
	struct page_list *pglist;
	int i;

	/* Calcular pde mediante direccionamiento virtual espejado */
	pde = (u32 *) (0xFFFFF000 | (((u32) v_addr & 0xFFC00000) >> 20));

	/* Crear la tabla de páginas si aún no existe */
	if ((*pde & PG_PRESENT) == 0) {

		/* Reservar una página para alojar la nueva tabla */
		newpg = get_page_from_heap();

		/* Limpiar las entradas de la nueva tabla */
		pt = (u32 *) newpg->v_addr;
		for (i = 1; i < 1024; i++)
			pt[i] = 0;

		/* Asignar la tabla en el directorio de páginas */
		*pde = (u32) newpg->p_addr | (PG_PRESENT | PG_WRITE | flags);

		/* Registrar la nueva tabla en la estructura del directorio */
		if (pd) {
			if (pd->pt) {
				pglist = (struct page_list *) kmalloc(sizeof(struct page_list));
				pglist->page = newpg;
				pglist->next = pd->pt;
				pglist->prev = 0;
				pd->pt->prev = pglist;
				pd->pt = pglist;
			} else {
				pd->pt = (struct page_list *) kmalloc(sizeof(struct page_list));
				pd->pt->page = newpg;
				pd->pt->next = 0;
				pd->pt->prev = 0;
			}
		}

	}

	/* Asignar la dirección física y las banderas en el pte */
	pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
	*pte = ((u32) p_addr) | (PG_PRESENT | PG_WRITE | flags);

	return 0;
}

/*
 * Remueve la entrada de la página especificada e invalida la entrada TLB del procesador.
 */
int pd_remove_page(char *v_addr)
{
	u32 *pte;

	if (get_p_addr(v_addr)) {
		pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
		*pte = (*pte & (~PG_PRESENT));
		asm("invlpg %0"::"m"(v_addr));     /* Invalidador de página TLB */
	}

	return 0;
}

/*
 * Retorna la dirección física asociada a una dirección virtual dada.
 */
char *get_p_addr(char *v_addr)
{
	u32 *pde;
	u32 *pte;

	pde = (u32 *) (0xFFFFF000 | (((u32) v_addr & 0xFFC00000) >> 20));
	if ((*pde & PG_PRESENT)) {
		pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
		if ((*pte & PG_PRESENT))
			return (char *) ((*pte & 0xFFFFF000) + (VADDR_PG_OFFSET((u32) v_addr)));
	}

	return 0;
}
