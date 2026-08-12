#include "types.h"
#include "list.h"
#include "lib.h"
#include "gdt.h"
#include "screen.h"
#include "io.h"
#include "idt.h"
#include "mm.h"
#include "process.h"
#include "boot.h"
#include "disk.h"
#include "kmalloc.h"
#include "ext2.h"
#include "elf.h"
#include "file.h"

/* kernel.c — arranque del sistema. kmain() es el punto de entrada en C del
 * núcleo (llamado desde boot.asm). Inicializa todos los subsistemas: GDT,
 * IDT, PIC, páginas (mm), monta la partición raíz EXT2, crea el terminal y
 * la tarea 0 (idle), y lanza el shell ("/bin/sh"). Después entra en un bucle
 * infinito que relanza el shell si algún proceso termina. */

/* ok_msg(): escribe "OK" en verde (attr 0x0A) al final de la línea actual,
 * desplazando el cursor a la columna 40, y restaura el color normal (07). */
void ok_msg(void)
{
	kX = 40;			/* columna donde imprimir. */
	kattr = 0x0A;			/* color verde sobre negro. */
	printk("OK\n");
	kattr = 0x07;			/* vuelve al blanco. */
}

/* kmain(): punto de entrada en C. Recibe mbi (info de boot multiboot: RAM). */
void kmain(struct multiboot_info *mbi)
{
	printk("Pepin is booting...\n");
	printk("RAM detected : %uk (lower), %uk (upper)\n", mbi->low_mem, mbi->high_mem);	/* la RAM del mbi. */

	cli;		/* desactiva las interrupciones durante el arranque. */

	/* Inicializamos la GDT y los segmentos (modo protegido propio) */
	printk("Loading GDT");
	init_gdt();
	asm("	movw $0x18, %%ax \n \
		movw %%ax, %%ss \n \
		movl %0, %%esp"::"i" (KERN_STACK));	/* una pila de núcleo (sel 0x18 + KERN_STACK). */
	ok_msg();

	/* Inicializamos la IDT (manejadores de EXCEPCIONES/IRQ/iTINT) */
	printk("Loading IDT");
	init_idt();
	ok_msg();

	/* Reprograma el PIC (los reubica las IRQ fuera de las excepciones) */
	printk("Configure PIC");
	init_pic();
	ok_msg();

	/* Carga el registro de tarea (TSS) para que la CPU sepa dónde quedan
	 * las pila de núcleo de cada proceso. */
	printk("Loading Task Register");
	asm("	movw $0x38, %ax; ltr %ax");	/* TSS = selector 0x38 de la GDT. */
	ok_msg();

	/* Activa el mmu: paginación y memoria virtual */
	printk("Enabling paging");
	init_mm(mbi->high_mem);
	ok_msg();

	hide_hw_cursor();		/* oculta el cursor de la VGA. */

	{
		struct partition *p1;	/* tabla de particiones (primera partición). */
		struct disk *hd;	/* disco lógico. */
		struct file *fp;	/* nodo del shell en la cache. */
		struct terminal tty1;	/* el terminal. */

		/* 
		 * Lee la información de la PRIMERA partición
		 */
		p1 = (struct partition *) kmalloc(sizeof(struct partition));
		disk_read(0, 0x01BE, (char *) p1, 16);	/* offset 0x01BE = cada las particiones. */
		printk("Partition found on block: %d, size: %d blocks, bootable: %x\n",
		     p1->s_lba, p1->size, p1->bootable);

		/*
		 * Reserva la estructura que almacena la información del filesystem
		 */
		hd = ext2_get_disk_info(0, p1);

		/* 
		 * Monta el disco sobre la raíz "/" 
		 */
		printk("Mount root partition (ext2fs)");
		f_root = init_root(hd);
		ok_msg();

		/* Inicializa el terminal (ningún proceso ni leyendo ni escribiendo) */
		tty1.pread = tty1.pwrite = 0;
		current_term = &tty1;

		/* 
		 * Inicializa el "thread" del núcleo (tarea 0)
		 */
		current = &p_list[0];
		current->pid = 0;
		current->state = 1;
		current->regs.cr3 = (u32) pd0;		/* usa el directorio de páginas del núcleo. */
		current->console = 0;
		current->pwd = f_root;			/* cwd de la tarea 0 = "/" */
		current->parent = &p_list[0];
		INIT_LIST_HEAD(&current->child);

		/* Lanzamiento del shell */
		fp = path_to_file("/bin/sh");		/* resuelve la ruta del ejecutable... */
		fp->inode = ext2_read_inode(hd, fp->inum);	/* ...lee su inodo... */
		load_task(hd, fp->inode, 0, 0);		/* ...y lo carga como tarea. */

		kattr = 0x47;
		printk("Interrupts are enable. System is ready !\n\n");
		kattr = 0x07;

		sti;		/* (hecho esto, ya se pueden recibir interrupciones). */

		while (1) {		/* bucle de la tarea idle: */
			if (n_proc == 0) {	/* no queda ninguna tarea... */
				cli;		/* ...desactiva intr... */
				load_task(hd, fp->inode, 0, 0);	/* ...y relanza el shell... */
				sti;		/* ...volviendo a activarlas. */
			}
		}
	}

}