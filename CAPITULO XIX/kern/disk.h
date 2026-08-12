/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/disk.h
 * Descripción: Declaraciones de funciones para la lectura y escritura a bajo nivel
 *              en el disco IDE (controlador ATA).
 * ==============================================================================
 */

#ifndef __DISK_H__
#define __DISK_H__

/*
 * Lee 'count' sectores (512 bytes por sector) desde el disco 'drive' iniciando
 * en el bloque LBA 'numblock', almacenándolos en 'buf'.
 */
int bl_read(int drive, int numblock, int count, char *buf);

/*
 * Escribe 'count' sectores (512 bytes por sector) en el disco 'drive' iniciando
 * en el bloque LBA 'numblock', leyendo los datos de 'buf'.
 */
int bl_write(int drive, int numblock, int count, char *buf);

/*
 * Lee una cantidad específica de bytes 'count' desde un desplazamiento en bytes 'offset'
 * del disco 'drive', copiando el resultado en 'buf'.
 */
int disk_read(int drive, int offset, char *buf, int count);

#endif /* __DISK_H__ */
