
/* disk.h — API de acceso al disco (ATA PIO, ver disk.c):
 * bl_read/bl_write trabajan por SECTORES (512 bytes); disk_read en
 * posiciones de byte (offset) sobre un buffer. drive indica el disco,
 * block el nº de sector, count el nº de sectores (o bytes). */

int bl_read(int, int, int, char *);	/* drive, block, count, buf */
int bl_write(int, int, int, char *);

int disk_read(int, int, char *, int);	/* drive, offset, buf, count */
