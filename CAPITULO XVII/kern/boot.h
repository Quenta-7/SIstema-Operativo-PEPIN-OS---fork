#include "types.h"

/* 
 * Estructura de información Multiboot proporcionada por GRUB/cargador.
 * GRUB pasa un puntero a esta estructura en el registro EBX al iniciar el kernel.
 */
struct multiboot_info {
	u32 flags;          /* Banderas que indican qué campos son válidos */
	u32 low_mem;        /* Cantidad de memoria convencional (RAM baja) en kilobytes (ej: 640 KB) */
	u32 high_mem;       /* Cantidad de memoria extendida (RAM alta) en kilobytes (ej: 130048 KB = ~127 MB) */
	u32 boot_device;    /* Dispositivo de arranque utilizado */
	u32 cmdline;        /* Dirección de la línea de comando del kernel */
	u32 mods_count;     /* Cantidad de módulos cargados */
	u32 mods_addr;      /* Dirección de la lista de módulos */
	struct {
		u32 num;
		u32 size;
		u32 addr;
		u32 shndx;
	} elf_sec;          /* Cabeceras de sección ELF del kernel cargado */
};
