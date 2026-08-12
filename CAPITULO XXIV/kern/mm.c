#include "types.h"
#include "lib.h"
#include "io.h"
#include "process.h"

#define __MM__
#include "mm.h"

#include "kmalloc.h"

/* mm.c — Gestión de MEMORIA del núcleo.
 * Coordina (a) la RAM física mediante un bitmap de marcos, (b) las páginas
 * virtuales del núcleo (heap de páginas) y (c) los directorios de páginas
 * de cada tarea (espacio de direcciones). También enciende la paginación
 * (pag 4 KB con flag de páginas de 4 MB para el núcleo) durante init_mm().
 * Todas las direcciones de página devueltas son FÍSICAS (v_addr/p_addr).

/*
 * get_page_frame(): reserva una página FÍSICA libre y la marca usada.
 * Recorre el bitmap (mem_bitmap) buscando el primer marco libre; lo marca
 * como ocupado y devuelve su dirección física (page * PAGESIZE).
 * Devuelve (char*)-1 si no queda ninguna página. */
char* get_page_frame(void)
{
	int byte, bit;
	int page = -1;			/* índice (número) de la página libre. */

	for (byte = 0; byte < RAM_MAXPAGE / 8; byte++)	/* recorre el bitmap por bytes... */
		if (mem_bitmap[byte] != 0xFF)		/* si el byte no está lleno... */
			for (bit = 0; bit < 8; bit++)	/* ...busca el bit libre dentro. */
				if (!(mem_bitmap[byte] & (1 << bit))) {	/* este bit está libre. */
					page = 8 * byte + bit;		/* pasa a índice global. */
					set_page_frame_used(page);	/* y lo marca como usado. */
					return (char *) (page * PAGESIZE);	/* devuelve su dirección física. */
				}
	return (char *) -1;			/* no hay páginas libres. */
}

/*
 * get_page_from_heap(): toma una página FÍSICA libre y la asocia a la primera
 * dirección virtual libre de la "zona" de páginas del núcleo del heap,
 * actualiza el directorio de páginas del núcleo (pd0) y devuelve la página
 * así materializada (struct page). Es la reserva de páginas vía heap. */
struct page* get_page_from_heap(void)
{
	struct page *pg;
	struct vm_area *area;
	char *v_addr, *p_addr;

	/* Toma una página FÍSICA libre: */
	p_addr = get_page_frame();
	if (p_addr < 0) {
		printk ("PANIC: get_page_from_heap(): no page frame available. System halted !\n");
		asm("hlt");		/* agotada la RAM física: detiene el sistema. */
	}

	/* Comprueba que quede espacio VIRTUAL en el heap del núcleo */
	if (list_empty(&kern_free_vm)) {
		printk ("PANIC: get_page_from_heap(): not memory left in page heap. System halted !\n");
		asm("hlt");
	}

	/* Toma la primera página virtual libre disponible */
	area = list_first_entry(&kern_free_vm, struct vm_area, list);
	v_addr = area->vm_start;

	/* Actualiza la lista de zonas libres del espacio virtual del núcleo */
	area->vm_start += PAGESIZE;		/* consume una página de la zona... */
	if (area->vm_start == area->vm_end) {	/* y si la zona se agota... */
		list_del(&area->list);		/* ...la retira de la lista... */
		kfree(area);			/* ...y libera su estructura. */
	}

	/* Da de alta el enlace física<->virtual en el directorio del núcleo */
	pd0_add_page(v_addr, p_addr, 0);

	/* Y materializa la página para el que la pidió */
	pg = (struct page*) kmalloc(sizeof(struct page));
	pg->v_addr = v_addr;		/* dirección virtual asignada. */
	pg->p_addr = p_addr;		/* dirección física del marco. */
	pg->list.next = 0;		/* aún no está en ninguna lista. */
	pg->list.prev = 0;

	return pg;
}

int release_page_from_heap(char *v_addr)
{
	struct vm_area *next_area, *prev_area, *new_area;
	char *p_addr;

	/* Recupera el marco físico de v_addr y lo libera */
	p_addr = get_p_addr(v_addr);	/* traduce la virtual a físico... */
	if (p_addr) {
		release_page_frame(p_addr);	/* ...y devuelve el marco al bitmap de libres. */
	}
	else {
		printk("WARNING: release_page_from_heap(): no page frame associated with v_addr %x\n", v_addr);
		return 1;			/* no había nada que liberar. */
	}

	/* Actualiza el directorio de páginas (quita la entrada de esta página) */
	pd_remove_page(v_addr);

	/* Localiza la zona libre inmediatamente posterior a v_addr */
	list_for_each_entry(next_area, &kern_free_vm, list) {
		if (next_area->vm_start > v_addr)
			break;
	}

	prev_area = list_entry(next_area->list.prev, struct vm_area, list);	/* y la zona anterior. */
	
	if (prev_area->vm_end == v_addr) {		/* si sigue a la zona anterior... */
		prev_area->vm_end += PAGESIZE;		/* ...la amplía otra página. */
		if (prev_area->vm_end == next_area->vm_start) {	/* y si ahora toca con la siguiente... */
			prev_area->vm_end = next_area->vm_end;	/* ...fusiona las dos: */
			list_del(&next_area->list);		/* quita la zona intermedia... */
			kfree(next_area);			/* ...y libera su estructura. */
		}
	}
	else if (next_area->vm_start == v_addr + PAGESIZE) {	/* si comienza justo después: */
		next_area->vm_start = v_addr;			/* ...hazla empezar aquí. */
	}
	else if (next_area->vm_start > v_addr + PAGESIZE) {	/* si queda hueco entre ambas: */
		new_area = (struct vm_area*) kmalloc(sizeof(struct vm_area));	/* crea una zona nueva... */
		new_area->vm_start = v_addr;		/* ...que es justo esta página... */
		new_area->vm_end = v_addr + PAGESIZE;
		list_add(&new_area->list, &prev_area->list);	/* ...y la inserta en orden. */
	}
	else {
		printk ("PANIC: release_page_from_heap(): corrupted linked list. System halted !\n");
		asm("hlt");				/* lista inconsistente: paro. */
	}

	return 0;
}

/*
 * init_mm(): arranca la gestión de memoria. Inicializa el bitmap de páginas
 * físicas, arma el directorio de páginas del núcleo (pd0) con la RAM mapeada
 * 1:1 (v_addr==p_addr) en los primeros 4 MB (páginas de 4 MB), enciende la
 * paginación en el procesador, e inicializa el heap del núcleo (kmalloc) y
 * la lista de zonas virtuales libres (kern_free_vm). */
void init_mm(u32 high_mem)
{
	int pg, pg_limit;
	unsigned long i;
	struct vm_area *p;

	/* Número de la última página (toda la RAM reportada por multiboot) */
	pg_limit = (high_mem * 1024) / PAGESIZE;

	/* Bitmap de páginas: dentro de la RAM todo está marcado LIBRE... */
	for (pg = 0; pg < pg_limit / 8; pg++)
		mem_bitmap[pg] = 0;

	/* ...y el resto (fuera de la RAM física) marcado OCUPADO (0xFF). */
	for (pg = pg_limit / 8; pg < RAM_MAXPAGE / 8; pg++)
		mem_bitmap[pg] = 0xFF;

	/* Páginas reservadas (ocupadas) con el núcleo cargado (hasta pg1_end) */
	for (pg = PAGE(0x0); pg < PAGE((u32) pg1_end); pg++) {
		set_page_frame_used(pg);
	}

	/* Primeras dos entradas: páginas de 4 MB que mapean el núcleo 1:1 */
	pd0[0] = ((u32) pg0 | (PG_PRESENT | PG_WRITE | PG_4MB));
	pd0[1] = ((u32) pg1 | (PG_PRESENT | PG_WRITE | PG_4MB));
	for (i = 2; i < 1023; i++) {	/* el resto de entradas: tablas de página */
		pd0[i] =
		    ((u32) pg1 + PAGESIZE * i) | (PG_PRESENT | PG_WRITE);

		/* Pone a cero la tabla de páginas para evitar mapeos "basura" */
		char *page_table = (char *) ((u32) pg1 + PAGESIZE * i);
		unsigned int j;
		for (j = 0; j < PAGESIZE; j++) {
			page_table[j] = 0;
		}
	}

	/* Truco mágico: la última entrada apunta al directorio él mismo */
	pd0[1023] = ((u32) pd0 | (PG_PRESENT | PG_WRITE));

	/* Enciende la paginación: carga CR3 con pd0, activa PSE y luego PG */
	asm("	mov %0, %%eax \n \
		mov %%eax, %%cr3 \n \
		mov %%cr4, %%eax \n \
		or %2, %%eax \n \
		mov %%eax, %%cr4 \n \
		mov %%cr0, %%eax \n \
		or %1, %%eax \n \
		mov %%eax, %%cr0"::"m"(pd0), "i"(PAGING_FLAG), "i"(PSE_FLAG));

	/* Inicializa el heap del núcleo que usará kmalloc */
	kern_heap = (char *) KERN_HEAP;
	ksbrk(1);			/* pide la primera página del heap. */

	/* Crea la lista de zonas virtuales LIBRES del heap de páginas */
	p = (struct vm_area*) kmalloc(sizeof(struct vm_area));
	p->vm_start = (char*) KERN_PG_HEAP;
	p->vm_end = (char*) KERN_PG_HEAP_LIM;
	INIT_LIST_HEAD(&kern_free_vm);
	list_add(&p->list, &kern_free_vm);

	return;
}

/*
 * pd_create(): crea e inicializa un espacio de direcciones (un page
 * directorio) para una tarea: copia la mitad del núcleo del pd0 (v_addr <
 * USER_OFFSET), deja vacía la mitad de usuario, y aplica el "truco mágico". */
struct page_directory *pd_create(void)
{
	struct page_directory *pd;
	u32 *pdir;
	int i;

	/* Prend et initialise une page pour le Page Directory */
	pd = (struct page_directory *) kmalloc(sizeof(struct page_directory));
	pd->base = get_page_from_heap();

	/* 
	 * Espace kernel. Les v_addr < USER_OFFSET sont adressees par la table
	 * de pages du noyau (pd0[]).
	 */
	pdir = (u32 *) pd->base->v_addr;
	for (i = 0; i < 256; i++)
		pdir[i] = pd0[i];

	/* Espace utilisateur */
	for (i = 256; i < 1023; i++)
		pdir[i] = 0;

	/* Page table mirroring magic trick !... */
	pdir[1023] = ((u32) pd->base->p_addr | (PG_PRESENT | PG_WRITE));


	/* Mise a jour de la liste des tables de pages de l'espace utilisateur */
	INIT_LIST_HEAD(&pd->pt);

	return pd;
}

int pd_destroy(struct page_directory *pd)
{
	struct page *pg;
	struct list_head *p, *n;

	/* Libere les pages correspondant aux tables */
	list_for_each_safe(p, n, &pd->pt) {
		pg = list_entry(p, struct page, list);
		release_page_from_heap(pg->v_addr);
		list_del(p);
		kfree(pg);
	}

	/* Libere la page correspondant au repertoire */
	release_page_from_heap(pd->base->v_addr);
	kfree(pd);

	return 0;
}

/* 
 * Met a jour l'espace d'adressage du noyau.
 * NOTE : cet espace est commun a tous les repertoires de pages.
 */
int pd0_add_page(char *v_addr, char *p_addr, int flags)
{
	u32 *pde;
	u32 *pte;

	if (v_addr > (char *) USER_OFFSET) {
		printk("ERROR: pd0_add_page(): %p is not in kernel space !\n", v_addr);
		return 0;
	}

	/* On verifie que la table de page est bien presente */
	pde = (u32 *) (0xFFFFF000 | (((u32) v_addr & 0xFFC00000) >> 20));
	if ((*pde & PG_PRESENT) == 0) {
		printk("PANIC: pd0_add_page(): kernel page table not found for v_addr %p. System halted !\n", v_addr);
		asm("hlt");
	}

	/* Modification de l'entree dans la table de page */
	pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
	*pte = ((u32) p_addr) | (PG_PRESENT | PG_WRITE | flags);

	return 0;
}

/* 
 * Met a jour le repertoire de pages courant
 * input:
 * 	v_addr : adresse lineaire de la page 
 * 	p_addr : adresse physique de la page allouee 
 * 	pd     : structure qui doit etre mise a jour avec les pages allouees
 */
int pd_add_page(char *v_addr, char *p_addr, int flags, struct page_directory *pd)
{
	u32 *pde;		/* adresse virtuelle de l'entree du repertoire de pages */
	u32 *pte;		/* adresse virtuelle de l'entree de la table de pages */
	u32 *pt;		/* adresse virtuelle de la table de pages */
	struct page *pg;
	int i;

	//// printk("DEBUG: pd_add_page(%p, %p, %d)\n", v_addr, p_addr, flags); /* DEBUG */

	/*
	 * La derniere entree du PageDir pointe sur lui-meme.
	 * Les adresses commencant par 0xFFC00000 utilisent cette entree et il
	 * s'ensuite que :
	 * - les 10 bits en 0x003FF000 sont un index dans le PageDir et designent une
	 *   PageTable. Les 12 derniers bits permettent de modifier une entree du PageTable
	 * - l'adresse 0xFFFFF000 designe le PageDir lui-meme
	 */
	pde = (u32 *) (0xFFFFF000 | (((u32) v_addr & 0xFFC00000) >> 20));

	/* 
	 * On cree la table de pages correspondante si elle n'est pas presente
	 */
	if ((*pde & PG_PRESENT) == 0) {

		/* 
		 * Allocation d'une page pour y mettre la table. 
		 */
		pg = get_page_from_heap();

		/* On initialise la nouvelle table de pages */
		pt = (u32 *) pg->v_addr;
		for (i = 1; i < 1024; i++)
			pt[i] = 0;

		/* On ajoute l'entree correspondante dans le repertoire */
		*pde = (u32) pg->p_addr | (PG_PRESENT | PG_WRITE | flags);

		/* On rajoute la nouvelle page dans la structure  passee en parametre */
		if (pd) 
			list_add(&pg->list, &pd->pt);
	}

	pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
	*pte = ((u32) p_addr) | (PG_PRESENT | PG_WRITE | flags);

	return 0;
}

int pd_remove_page(char *v_addr)
{
	u32 *pte;

	if (get_p_addr(v_addr)) {
		pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
		*pte = (*pte & (~PG_PRESENT));
		asm("invlpg %0"::"m"(v_addr));
	}

	return 0;
}

/*
 * Retourne l'adresse physique de la page associee a l'adresse virtuelle passee
 * en argument
 */
char *get_p_addr(char *v_addr)
{
	u32 *pde;		/* adresse virtuelle de l'entree du repertoire de pages */
	u32 *pte;		/* adresse virtuelle de l'entree de la table de pages */

	pde = (u32 *) (0xFFFFF000 | (((u32) v_addr & 0xFFC00000) >> 20));
	if ((*pde & PG_PRESENT)) {
		pte = (u32 *) (0xFFC00000 | (((u32) v_addr & 0xFFFFF000) >> 10));
		if ((*pte & PG_PRESENT))
			return (char *) ((*pte & 0xFFFFF000) + (VADDR_PG_OFFSET((u32) v_addr)));
	}

	return 0;
}
