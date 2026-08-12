/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/disk.c
 * Descripción: Controlador de disco duro ATA/IDE (PATA). Implementa comandos de
 *              direcionamiento LBA de 28 bits para lectura y escritura de sectores
 *              físicos de 512 bytes y una abstracción por bytes (disk_read).
 * ==============================================================================
 */

#include "types.h"
#include "kmalloc.h"
#include "io.h"
#include "lib.h"

/*
 * Envía los parámetros iniciales del comando LBA al controlador ATA/IDE.
 * 'drive': número de unidad (0 = Master, 1 = Slave).
 * 'numblock': número de bloque LBA de 28 bits.
 * 'count': cantidad de sectores a transferir.
 */
int bl_common(int drive, int numblock, int count)
{
	/* Esperar a que el disco libere el bit BSY (Busy / Ocupado) en el puerto de estado 0x1F7 */
	while (inb(0x1F7) & 0x80);

	/* Seleccionar el disco (puerto 0x1F6) en modo LBA con los 4 bits más altos del bloque */
	outb(0x1F6, 0xE0 | (drive << 4) | ((numblock >> 24) & 0x0F));

	/* Retardo de 400 ns mediante 4 lecturas consecutivas del puerto de estado */
	inb(0x1F7);
	inb(0x1F7);
	inb(0x1F7);
	inb(0x1F7);

	outb(0x1F1, 0x00);	                        /* Byte nulo al puerto de características 0x1F1 */
	outb(0x1F2, count);	                        /* Conteo de sectores a transferir */
	outb(0x1F3, (unsigned char) numblock);	        /* Bits 0-7 de la dirección LBA */
	outb(0x1F4, (unsigned char) (numblock >> 8));	/* Bits 8-15 de la dirección LBA */
	outb(0x1F5, (unsigned char) (numblock >> 16));	/* Bits 16-23 de la dirección LBA */

	return 0;
}

/*
 * Lee 'count' sectores (512 bytes por sector) desde la posición LBA 'numblock'
 * y los almacena en el búfer 'buf'.
 */
int bl_read(int drive, int numblock, int count, char *buf)
{
	u16 tmpword;
	int s, idx;

	/* Configurar los registros I/O del controlador ATA */
	bl_common(drive, numblock, count);

	/* Enviar comando 0x20: Read Sectors (Lectura de sectores) */
	outb(0x1F7, 0x20);

	for (s = 0; s < count; s++) {
		/* Esperar a que BSY se limpie y DRQ (Data Request, bit 3) se active por sector */
		while ((inb(0x1F7) & 0x88) != 0x08);

		/* Leer 256 palabras (512 bytes) del puerto de datos 0x1F0 */
		for (idx = 0; idx < 256; idx++) {
			tmpword = inw(0x1F0);
			buf[(s * 256 + idx) * 2] = (unsigned char) tmpword;
			buf[(s * 256 + idx) * 2 + 1] = (unsigned char) (tmpword >> 8);
		}
	}

	return count;
}

/*
 * Escribe 'count' sectores (512 bytes por sector) en la posición LBA 'numblock'
 * tomando los datos desde 'buf'.
 */
int bl_write(int drive, int numblock, int count, char *buf)
{
	u16 tmpword;
	int s, idx;

	/* Configurar los registros I/O del controlador ATA */
	bl_common(drive, numblock, count);

	/* Enviar comando 0x30: Write Sectors (Escritura de sectores) */
	outb(0x1F7, 0x30);

	for (s = 0; s < count; s++) {
		/* Esperar a que el controlador esté listo (DRQ activo y BSY inactivo) */
		while ((inb(0x1F7) & 0x88) != 0x08);

		/* Escribir 256 palabras (512 bytes) al puerto de datos 0x1F0 */
		for (idx = 0; idx < 256; idx++) {
			tmpword = (buf[(s * 256 + idx) * 2 + 1] << 8) | buf[(s * 256 + idx) * 2];
			outw(0x1F0, tmpword);
		}
	}

	return count;
}

/* 
 * Lee una cantidad arbitraria de bytes ('count') desde una posición arbitraria ('offset')
 * del disco. Realiza el cálculo de bloques necesarios y la gestión de búferes.
 */
int disk_read(int drive, int offset, char *buf, int count)
{
	char *bl_buffer;
	int bl_begin, bl_end, blocks;

	/* Calcular el sector inicial y final abarcado */
	bl_begin = offset / 512;
	bl_end = (offset + count) / 512;
	blocks = bl_end - bl_begin + 1;

	/* Reservar memoria temporal para contener los sectores de disco completos */
	bl_buffer = (char *) kmalloc(blocks * 512);

	/* Leer los sectores físicos necesarios */
	bl_read(drive, bl_begin, blocks, bl_buffer);

	/* Copiar solo la porción de bytes solicitada al búfer de destino */
	memcpy(buf, (char *) (bl_buffer + offset % 512), count);

	/* Liberar el búfer temporal */
	kfree(bl_buffer);

	return count;
}
