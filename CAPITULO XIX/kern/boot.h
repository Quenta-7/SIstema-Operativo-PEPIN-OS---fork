/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/boot.h
 * Descripción: Estructuras e información pasadas por el cargador de arranque
 *              Multiboot (GRUB) al iniciar el kernel.
 * ==============================================================================
 */

#ifndef __BOOT_H__
#define __BOOT_H__

#include "types.h"

/*
 * Estructura de datos según la especificación Multiboot.
 * Contiene información entregada por GRUB sobre la memoria RAM detectada,
 * dispositivos de arranque, líneas de comando y secciones del formato ELF.
 */
struct multiboot_info {
	u32 flags;          /* Banderas indicadoras de campos válidos */
	u32 low_mem;        /* Memoria convencional (0-640 KB) en KB */
	u32 high_mem;       /* Memoria extendida (por encima de 1 MB) en KB */
	u32 boot_device;    /* Dispositivo desde donde se inició el sistema */
	u32 cmdline;        /* Dirección de la cadena de parámetros del kernel */
	u32 mods_count;     /* Cantidad de módulos cargados */
	u32 mods_addr;      /* Dirección de la lista de módulos */
	struct {
		u32 num;
		u32 size;
		u32 addr;
		u32 shndx;
	} elf_sec;          /* Información del mapa de secciones ELF */
};

#endif /* __BOOT_H__ */
