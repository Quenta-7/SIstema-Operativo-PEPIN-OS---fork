/* boot.h — Estructura "multiboot_info": la tabla de información que GRUB le
 * deja al núcleo (puntero en ebx, ver boot.asm). kmain() la usa sobre todo
 * para conocer la cantidad de memoria (low_mem, high_mem en KB) con la que
 * arrancar el gestor de páginas (init_mm). */
#include "types.h"

struct multiboot_info {
	u32 flags;		/* qué campos están presentes/válidos. */
	u32 low_mem;		/* memoria Baja (KB, == primeros 1 MB). */
	u32 high_mem;		/* memoria ALTA (KB, a partir de 1 MB): lo usable. */
	u32 boot_device;		/* dispositivo desde el que se arrancó. */
	u32 cmdline;		/* línea de comandos pasada al núcleo. */
	u32 mods_count;		/* nº de módulos cargados (none aquí). */
	u32 mods_addr;		/* tabla de módulos. */
	struct {		/* información de los ELF sections (opcional): */
		u32 num;		/* nº de secciones. */
		u32 size;		/* tamaño. */
		u32 addr;		/* dirección. */
		u32 shndx;		/* índice de la tabla de cadenas. */
	} elf_sec;
};
