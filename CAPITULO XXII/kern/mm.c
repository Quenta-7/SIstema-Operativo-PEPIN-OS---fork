#include "types.h"
#include "lib.h"
#include "io.h"
#include "process.h"

#define __MM__
#include "mm.h"

#include "kmalloc.h"

/*
 * Parcours le bitmap a la recherche d'une page libre et la marque
 * comme utilisee avant de retourner son adresse physique.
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
 * Recherche une page virtuelle libre dans l'espace d'adresses virtuelles du
 * noyau. La fonction demande ensuite une page physique libre a associer.
 * NOTE: ces pages sont dans l'espace d'adressage du noyau. Celui-ci est mis a
 * jour.
 */
struct page* get_page_from_heap(void)
{
	struct page *pg;
	struct vm_area *p;
	char *v_addr, *p_addr;

	/* Prend une page physique libre */
	p_addr = get_page_frame();
	if (p_addr < 0) {
		printk ("PANIC: get_page_from_heap(): no page frame available. System halted !\n");
		asm("hlt");
	}

	/* Verifie si il y a une page virtuelle libre */
	if (free_vm->vm_end == free_vm->vm_start) {
		printk ("PANIC: get_page_from_heap(): not memory left in page heap. System halted !\n");
		asm("hlt");
	}

	/* Prend une page virtuelle libre */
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

	/* Met a jour l'espace d'adressage du noyau */
	pd0_add_page(v_addr, p_addr, 0);

	/* Renvoie la page */
	pg = (struct page*) kmalloc(sizeof(struct page));
	pg->v_addr = v_addr;
	pg->p_addr = p_addr;

	return pg;
}

int release_page_from_heap(char *v_addr)
{
	struct vm_area *p, *to_del, *new_vm_area;
	char *p_addr;

	/* Retrouve la page frame associee a v_addr et la libere */
	p_addr = get_p_addr(v_addr);
	if (p_addr) {
		release_page_frame(p_addr);
	}
	else {
		printk("WARNING: release_page_from_heap(): no page frame associated with v_addr %x\n", v_addr);
		return 1;
	}

	/* Met a jour le repertoire de pages */
	pd_remove_page(v_addr);

	/* Met a jour la liste d'adresses virtuelles libres */
	p = free_vm;
	while (p->vm_start < v_addr && p->next)
		p = p->next;

	//// printk("DEBUG: v_addr: %p, p->vm_start: %p, p->vm_end: %p\n", v_addr, p->vm_start, p->vm_end);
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
 * Initialise le bitmap memoire et cree le repertoire de pages du kernel.
 * Utilise un identity mapping tel que vaddr = paddr sur 4Mo 
 */
void init_mm(u32 high_mem)
{
	int pg, pg_limit;
	unsigned long i;

	/* Numero de la derniere page */
	pg_limit = (high_mem * 1024) / PAGESIZE;

	/* Initialisation du bitmap de pages physiques */
	for (pg = 0; pg < pg_limit / 8; pg++)
		mem_bitmap[pg] = 0;

	for (pg = pg_limit / 8; pg < RAM_MAXPAGE / 8; pg++)
		mem_bitmap[pg] = 0xFF;

	/* Pages reservees pour le noyau */
	for (pg = PAGE(0x0); pg < PAGE((u32) pg1_end); pg++) {
		set_page_frame_used(pg);
	}

	/* Zero-out kernel page tables to prevent garbage mappings */
	{
		char *p;
		for (p = pg1 + PAGESIZE * 2; p < pg1_end; p++)
			*p = 0;
	}

	/* Initialisation du repertoire de pages */
	pd0[0] = ((u32) pg0 | (PG_PRESENT | PG_WRITE | PG_4MB));
	pd0[1] = ((u32) pg1 | (PG_PRESENT | PG_WRITE | PG_4MB));
	for (i = 2; i < 1023; i++)
		pd0[i] =
		    ((u32) pg1 + PAGESIZE * i) | (PG_PRESENT | PG_WRITE);

	/* Page table mirroring magic trick ! */
	pd0[1023] = ((u32) pd0 | (PG_PRESENT | PG_WRITE));

	/* Passe en mode pagination */
	asm("	mov %0, %%eax \n \
		mov %%eax, %%cr3 \n \
		mov %%cr4, %%eax \n \
		or %2, %%eax \n \
		mov %%eax, %%cr4 \n \
		mov %%cr0, %%eax \n \
		or %1, %%eax \n \
		mov %%eax, %%cr0"::"m"(pd0), "i"(PAGING_FLAG), "i"(PSE_FLAG));

	/* Initialisation du heap du noyau utilise par kmalloc */
	kern_heap = (char *) KERN_HEAP;
	ksbrk(1);

	/* Initialisation de la liste d'adresses virtuelles libres */
	free_vm = (struct vm_area*) kmalloc(sizeof(struct vm_area));
	free_vm->vm_start = (char*) KERN_PG_HEAP;
	free_vm->vm_end = (char*) KERN_PG_HEAP_LIM;
	free_vm->next = 0;
	free_vm->prev = 0;

	return;
}

/*
 * Cree et initialise un rep. de pages pour une tache
 */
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
	pd->pt = 0;

	return pd;
}

int pd_destroy(struct page_directory *pd)
{
	struct page_list *pgh, *oldpgh;

	/* Libere la page correspondant au repertoire */
	release_page_from_heap(pd->base->v_addr);

	/* Libere les pages correspondant aux tables */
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
 * Met a jour le rep. de pages courant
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
	struct page *newpg;
	struct page_list *pglist;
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
		newpg = get_page_from_heap();

		/* On initialise la nouvelle table de pages */
		pt = (u32 *) newpg->v_addr;
		for (i = 1; i < 1024; i++)
			pt[i] = 0;

		/* On ajoute l'entree correspondante dans le repertoire */
		*pde = (u32) newpg->p_addr | (PG_PRESENT | PG_WRITE | flags);

		/* On rajoute la nouvelle page dans la structure  passee en parametre */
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
