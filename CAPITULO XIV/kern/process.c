#include "lib.h"
#include "mm.h"

#define __PLIST__
#include "process.h"

/*
 * load_task — Carga el código de una función en una dirección física y configura
 * las estructuras de páginas y registros necesarios en el PCB de la tarea.
 */
void load_task(u32 * code_phys_addr, u32 * fn, unsigned int code_size)
{
	u32 page_base, pages;
	u32 *pd;
	int i;

	/* 1. Copiar el código del programa a la dirección física especificada */
	memcpy((char *) code_phys_addr, (char *) fn, code_size);

	/* 2. Actualizar el mapa de bits marcando las páginas físicas copiadas como usadas */
	page_base = (u32) PAGE(code_phys_addr);

	if (code_size % PAGESIZE)
		pages = code_size / PAGESIZE + 1;
	else
		pages = code_size / PAGESIZE;

	for (i = 0; i < pages; i++)
		set_page_frame_used(page_base + i);

	/* 3. Crear el directorio y las tablas de páginas específicas de la tarea */
	pd = pd_create(code_phys_addr, code_size);

	/* 4. Inicializar el contexto de registros en el bloque PCB */
	p_list[n_proc].pid = n_proc;
	p_list[n_proc].regs.ss = 0x33;         /* Selector de segmento de pila de usuario */
	p_list[n_proc].regs.esp = 0x40001000;  /* Dirección de inicio de la pila de usuario */
	p_list[n_proc].regs.cs = 0x23;         /* Selector de segmento de código de usuario */
	p_list[n_proc].regs.eip = 0x40000000;  /* Dirección virtual de inicio de ejecución (EIP) */
	p_list[n_proc].regs.ds = 0x2B;         /* Selector de segmento de datos de usuario */
	p_list[n_proc].regs.cr3 = (u32) pd;     /* Directorio de páginas de la tarea */

	n_proc++;
}
