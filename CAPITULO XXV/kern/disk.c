#include "types.h"
#include "kmalloc.h"
#include "io.h"
#include "lib.h"

/* disk.c — acceso al disco duro mediante ATA PIO (puertos 0x1F0-0x1F7).
 * Trabaja en modo LBA-28 (dirección lineal de sector de 28 bits). bl_common()
 * prepara el comando, bl_read()/bl_write() hacen la transferencia sector a
 * sector, y disk_read() ofrece una lectura "de bytes" arbitraria que oculta
 * la granularidad del sector (512 bytes), usando un buffer intermedio. */

/* bl_common(): escribe en los registros ATA los parámetros de un acceso
 * (unidad master/slave, dirección LBA y número de sectores) para READING o
 * para ESCRITURA; no inicia la transferencia. */
int bl_common(int drive, int numblock, int count)
{
	/* Espera a que el controlador se despeje (bit BSY) antes de escribir */
	while (inb(0x1F7) & 0x80);

	/* Selecciona la unidad (0x1F6): master/slave + bits altos del LBA */
	outb(0x1F6, 0xE0 | (drive << 4) | ((numblock >> 24) & 0x0F));

	/* Pequeña espera de 400 ns (4 lecturas del puerto de estado) */
	inb(0x1F7);
	inb(0x1F7);
	inb(0x1F7);
	inb(0x1F7);

	outb(0x1F1, 0x00);						/* byte NULO al puerto 0x1F1 (features). */
	outb(0x1F2, count);						/* nº de sectores a transferir. */
	outb(0x1F3, (unsigned char) numblock);				/* bits 0-7 de la dirección del bloque. */
	outb(0x1F4, (unsigned char) (numblock >> 8));			/* bits 8-15. */
	outb(0x1F5, (unsigned char) (numblock >> 16));			/* bits 16-23. */

	return 0;
}

/* bl_read(): lee 'count' SECTORES a partir de 'numblock' en 'buf' (512 bytes
 * cada sector). 0x20 es el comando "READ SECTOR(S)". */
int bl_read(int drive, int numblock, int count, char *buf)
{
	u16 tmpword;			/* palabra (2 bytes) leída del registro de datos. */
	int s, idx;			/* índice de sector y de palabra. */

	bl_common(drive, numblock, count);	/* escribe los parámetros... */
	outb(0x1F7, 0x20);		/* ...y lanza "READ SECTORS". */

	for (s = 0; s < count; s++) {	/* por cada sector: */
		/* Espera a que se borre BSY y se ponga DRQ (bit 3) */
		while ((inb(0x1F7) & 0x88) != 0x08);

		for (idx = 0; idx < 256; idx++) {	/* 256 palabras de 16 bits = 512 bytes: */
			tmpword = inw(0x1F0);		/* lee del registro de datos... */
			buf[(s * 256 + idx) * 2] = (unsigned char) tmpword;	/* byte bajo... */
			buf[(s * 256 + idx) * 2 + 1] = (unsigned char) (tmpword >> 8);	/* ...y alto. */
		}
	}

	return count;
}

/* bl_write(): escribe 'count' sectores. 0x30 es "WRITE SECTORS". */
int bl_write(int drive, int numblock, int count, char *buf)
{
	u16 tmp_word;
	int s, idx;

	bl_common(drive, numblock, count);	/* parámetros... */
	outb(0x1F7, 0x30);		/* ...y lanza "WRITE SECTORS". */

	for (s = 0; s < count; s++) {
		/* Espera a que BSY se limpie y DRQ (bit 3) se active */
		while ((inb(0x1F7) & 0x88) != 0x08);

		for (idx = 0; idx < 256; idx++) {	/* reconstruye palabras de 16 bits... */
			tmp_word = (buf[(s * 256 + idx) * 2 + 1] << 8) | buf[(s * 256 + idx) * 2];	/* de dos bytes... */
			outw(0x1F0, tmp_word);		/* y las escribe al puerto de datos. */
		}
	}

	return count;
}

/* 
 * disk_read(): lee 'count' bytes desde 'offset' (posiciones de BYTE) y los
 * deja en 'buf'. Como los sectores son de 512 bytes, calcula los sectores que
 * cubre el rango, los lee juntos y copia la parte interesante. */
int disk_read(int drive, int offset, char *buf, int count)
{
	char *bl_buffer;		/* buffer intermedio (sectores enteros). */
	int bl_begin, bl_end, blocks;	/* sector inicial, final y total de sectores. */

	bl_begin = offset / 512;		/* primer sector implicado... */
	bl_end = (offset + count) / 512;	/* último sector implicado... */
	blocks = bl_end - bl_begin + 1;		/* ...y su número. */

	bl_buffer = (char *) kmalloc(blocks * 512);

	bl_read(drive, bl_begin, blocks, bl_buffer);	/* lee esos sectores enteros... */
	memcpy(buf, (char *) (bl_buffer + offset % 512), count);	/* ...y copia solo el tramo pedido. */

	kfree(bl_buffer);			/* suelta el buffer temporal. */

	return count;
}