#include "elf.h"
#include "ext2.h"
#include "mm.h"
#include "lib.h"
#include "kmalloc.h"

/* elf.c — Carga de un ejecutable ELF32 en la memoria de un proceso.
 * is_elf() comprueba la "magia" del encabezado; load_elf() recorre los
 * "program headers" y copia los segmentos (p_un tipo PT_LOAD) a sus
 * direcciones virtuales, distinguiendo la zona ejecutable/rodata (PF_X+PF_R)
 * del segmento BSS (PF_W+PF_R), y rellena con ceros la parte que excede de
 * filesz (la sección .bss). NOTA: los datos aquí volcados resuelven así el
 * "demand paging" de cada segmento al rellenarse a medida que se pisan. */

/* 
 * is_elf(): comprueba que el fichero cuya dirección se pasa por argumento sea
 * un ELF válido, verificando los 4 primeros bytes de la cabecera (magia):
 * 0x7F, 'E', 'L', 'F'. Imprime esos bytes por debug. */
int is_elf(char *file)
{
	Elf32_Ehdr *hdr;	/* tratamiento del fichero como cabecera ELF32. */

	hdr = (Elf32_Ehdr *) file;
	printk("Calificando ejecutable (ELF): bytes %x %x %x %x\n",	/* muestra la magia leída... */
		(unsigned char)hdr->e_ident[0],
		(unsigned char)hdr->e_ident[1],
		(unsigned char)hdr->e_ident[2],
		(unsigned char)hdr->e_ident[3]);
	if (hdr->e_ident[0] == 0x7f && hdr->e_ident[1] == 'E'	/* ¿es ELF legítimo? */
	    && hdr->e_ident[2] == 'L' && hdr->e_ident[3] == 'F')
		return 1;
	else
		return 0;
}

/* load_elf(): carga el ejecutable ELF en la memoria lógica de un proceso
 * (proc). Copia cada segmento PT_LOAD a su dirección virtual y fija en el
 * proceso los límites de la zona exec y de la .bss. Devuelve la dirección de
 * ENTRADA (e_entry) o 0 si falla algo. */
u32 load_elf(char *file, struct process *proc)
{
	char *p;		/* para rellenar la zona bss con ceros. */
	u32 v_begin, v_end;	/* dirección virtual de comienzo y fin del segmento. */
	Elf32_Ehdr *hdr;	/* cabecera ELF. */
	Elf32_Phdr *p_entry;	/* cada entrada de "program header". */
	int i, pe;		/* contadores: índice general y de entradas PH. */

	hdr = (Elf32_Ehdr *) file;
	p_entry = (Elf32_Phdr *) (file + hdr->e_phoff);		/* apunta a la tabla de program headers. */

	if (!is_elf(file)) {			/* valida primero la magia: */
		printk("INFO: load_elf(): file not in ELF format !\n");
		return 0;
	}

	for (pe = 0; pe < hdr->e_phnum; pe++, p_entry++) {	/* Recorre cada program header: */

		if (p_entry->p_type == PT_LOAD) {	/* solo interesan los segmentos cargables: */
			v_begin = p_entry->p_vaddr;
			v_end = p_entry->p_vaddr + p_entry->p_memsz;

			/* El segmento debe caer dentro del espacio de usuario: */
			if (v_begin < USER_OFFSET) {			/* no por debajo de USER_OFFSET: */
				printk ("INFO: load_elf(): can't load executable below %p\n", USER_OFFSET);
				return 0;
			}

			if (v_end > USER_STACK) {			/* ni por encima de la pila: */
				printk ("INFO: load_elf(): can't load executable above %p\n", USER_STACK);
				return 0;
			}


			/* Descripción de la zona exec + rodata (solo lectura/ejecución) */
			if (p_entry->p_flags == PF_X + PF_R) {	
				proc->b_exec = (char*) v_begin;		/* principio del código... */
				proc->e_exec = (char*) v_end;		/* ...y su fin. */
			}

			/* Descripción de la zona .bss (escritura) */
			if (p_entry->p_flags == PF_W + PF_R) {	
				proc->b_bss = (char*) v_begin;
				proc->e_bss = (char*) v_end;
			}

			/* Copia los DATOS del segmento del archivo a su dirección virtual */
			memcpy((char *) v_begin, (char *) (file + p_entry->p_offset), p_entry->p_filesz);

			/* Si el segmento en memoria es más grande que en el fichero (p.ej. .bss),
			 * se rellena con ceros la parte que falta (hasta p_memsz). */
			if (p_entry->p_memsz > p_entry->p_filesz)
				for (i = p_entry->p_filesz, p = (char *) p_entry->p_vaddr; i < p_entry->p_memsz; i++)
					p[i] = 0;
		}
	}

	/* Devuelve el punto de ENTRADA del programa (primera instrucción a ejecutar) */
	return hdr->e_entry;
}