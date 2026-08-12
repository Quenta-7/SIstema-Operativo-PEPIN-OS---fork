#include "ext2.h"
#include "disk.h"
#include "kmalloc.h"
#include "lib.h"

/* ext2.c — Lectura de un volumen EXT2. Baja hasta el hardware (disk.c) para
 * recuperar del disco las estructuras del sistema de ficheros: el superbloque
 * (info del volumen), los descriptores de grupo, los inodos y, por último, el
 * CONTENIDO de un archivo concatenando sus bloques (directos, indirecto,
 * doble y triple). "s_part" es el offset (en bytes) del inicio de la
 * partición dentro del disco. */

/* ext2_get_disk_info(): crea y rellena la estructura "struct disk" (el disco
 * lógico) con los datos de la partición y del superbloque. Devuelve el puntero. */
struct disk *ext2_get_disk_info(int device, struct partition *part)
{
	int i, j;		/* para el cálculo del nº de grupos. */
	struct disk *hd;

	hd = (struct disk *) kmalloc(sizeof(struct disk));	/* reserva la estructura del disco. */

	hd->device = device;	/* guarda el número de dispositivo. */
	hd->part = part;	/* guarda los datos de la partición. */
	hd->sb = ext2_read_sb(hd, part->s_lba * 512);	/* lee el superbloque (al inicio de la partición). */
	hd->blocksize = 1024 << hd->sb->s_log_block_size;	/* tamaño físico del bloque: 1024 << log. */

	/* nº de grupos de bloques (redondeo hacia arriba): */
	i = (hd->sb->s_blocks_count / hd->sb->s_blocks_per_group) +
	    ((hd->sb->s_blocks_count % hd->sb->s_blocks_per_group) ? 1 : 0);
	/* nº de grupos de inodos (redondeo hacia arriba): */
	j = (hd->sb->s_inodes_count / hd->sb->s_inodes_per_group) +
	    ((hd->sb->s_inodes_count % hd->sb->s_inodes_per_group) ? 1 : 0);
	hd->groups = (i > j) ? i : j;		/* nos quedamos con el mayor. */

	hd->gd = ext2_read_gd(hd, part->s_lba * 512);	/* y leemos los descriptores de grupo. */

	return hd;
}

/* ext2_read_sb(): lee el superbloque. En EXT2 se guarda a los 1024 bytes del
 * comienzo de la partición. */
struct ext2_super_block *ext2_read_sb(struct disk *hd, int s_part)
{
	struct ext2_super_block *sb;

	sb = (struct ext2_super_block *) kmalloc(sizeof(struct ext2_super_block));
	disk_read(hd->device, s_part + 1024, (char *) sb, sizeof(struct ext2_super_block));	/* offset 1024 => superbloque. */

	return sb;
}

/* ext2_read_gd(): lee TODOS los descriptores de grupo ("group descriptors").
 * Cada grupo lleva uno; se colocan justo después de la copia del superbloque
 * (desplazamiento 2048 para bloques de 1024, o si no, el blocksize del FS). */
struct ext2_group_desc *ext2_read_gd(struct disk *hd, int s_part)
{
	struct ext2_group_desc *gd;
	int offset, gd_size;			/* desplazamiento y tamaño de la tabla de descriptores. */

	/* localización del bloque de descriptores: */
	offset = (hd->blocksize == 1024) ? 2048 : hd->blocksize;	/* detrás de la copia del superbloque. */

	/* tamaño que ocupan los descriptores (uno por grupo) */
	gd_size = hd->groups * sizeof(struct ext2_group_desc);

	/* creación del array de descriptores: */
	gd = (struct ext2_group_desc *) kmalloc(gd_size);

	disk_read(hd->device, s_part + offset, (char *) gd, gd_size);		/* lo lee completo. */

	return gd;
}

/* ext2_read_inode(): devuelve la estructura del inodo a partir de su número.
 * Averigua su grupo, su índice dentro del grupo y lee su posición en disco
 * (tabla de inodos: bg_inode_table * blocksize + index * tamaño_inodo). */
struct ext2_inode *ext2_read_inode(struct disk *hd, int i_num)
{
	int gr_num, index, offset;
	struct ext2_inode *inode;

	inode = (struct ext2_inode *) kmalloc(hd->sb->s_inode_size);			/* caja para el inodo leído. */

	/* grupo que contiene el inodo */
	gr_num = (i_num - 1) / hd->sb->s_inodes_per_group;

	/* índice del inodo dentro de su grupo */
	index = (i_num - 1) % hd->sb->s_inodes_per_group;

	/* offset del inodo sobre el disco */
	offset = hd->gd[gr_num].bg_inode_table * hd->blocksize + index * hd->sb->s_inode_size;

	/* lectura: */
	disk_read(hd->device, (hd->part->s_lba * 512) + offset, (char *) inode, hd->sb->s_inode_size);

	return inode;
}

/* ext2_read_file(): lee el CONTENIDO completo de un archivo (todos sus
 * bloques) y lo devuelve en un buffer (mmap_base) de i_size bytes. Recorre los
 * bloques directos (i_block[0..11]), indirecto (i_block[12]), doble
 * (i_block[13]) y triple (i_block[14]), copiando bloque a bloque. */
char *ext2_read_file(struct disk *hd, struct ext2_inode *inode)
{
	char *mmap_base, *mmap_head, *buf;	/* buffer de salida y su "cabeza", y buffer de 1 bloque. */

	int *p, *pp, *ppp;		/* tablas de bloques para cada indirecto. */
	int i, j, k;			/* índices de los 4 niveles. */
	int n, size;			/* n = cuánto copiar, size = lo que falta. */

	buf = (char *) kmalloc(hd->blocksize);		/* buffer de los datos de 1 bloque. */
	p = (int *) kmalloc(hd->blocksize);		/* tabla del 1er nivel indirecto. */
	pp = (int *) kmalloc(hd->blocksize);		/* tabla del 2º "     	". */
	ppp = (int *) kmalloc(hd->blocksize);		/* tabla del 3er "      ". */

	/* size total del archivo */
	size = inode->i_size;
	mmap_head = mmap_base = kmalloc(size);		/* buffer de salida (todo el archivo). */

	/* bloques DIRECTOS: los 12 primeros del inodo */
	for (i = 0; i < 12 && inode->i_block[i]; i++) {	/* mientras haya bloque en i_block[i]: */
		disk_read(hd->device, (hd->part->s_lba * 512) + inode->i_block[i] * hd->blocksize, buf, hd->blocksize);

		n = ((size > hd->blocksize) ? hd->blocksize : size);	/* copiaré un bloque o lo que quede. */
		memcpy(mmap_head, buf, n);
		mmap_head += n;
		size -= n;
	}

	/* bloque INDIRECTO: i_block[12] apunta a una tabla de bloques */
	if (inode->i_block[12]) {
		/* lee la tabla de bloques (inodo -> tabla) */
		disk_read(hd->device, (hd->part->s_lba * 512) + inode->i_block[12] * hd->blocksize, (char *) p, hd->blocksize);

		for (i = 0; i < hd->blocksize / 4 && p[i]; i++) {	/* por cada entrada de la tabla (p): */
			disk_read(hd->device, (hd->part->s_lba * 512) + p[i] * hd->blocksize, buf, hd->blocksize);

			n = ((size > hd->blocksize) ? hd->blocksize : size);
			memcpy(mmap_head, buf, n);
			mmap_head += n;
			size -= n;
		}
	}

	/* bloque DOBLE-INDIRECTO: i_block[13] -> tabla -> tabla */
	if (inode->i_block[13]) {
		disk_read(hd->device, (hd->part->s_lba * 512) + inode->i_block[13] * hd->blocksize, (char *) p, hd->blocksize);

		for (i = 0; i < hd->blocksize / 4 && p[i]; i++) {	/* 1er nivel: */
			disk_read(hd->device, (hd->part->s_lba * 512) + p[i] * hd->blocksize, (char *) pp, hd->blocksize);

			for (j = 0; j < hd->blocksize / 4 && pp[j]; j++) {	/* 2º nivel: el bloque de DATOS. */
				disk_read(hd->device, (hd->part->s_lba * 512) + pp[j] * hd->blocksize, buf, hd->blocksize);

				n = ((size > hd->blocksize) ? hd->blocksize : size);
				memcpy(mmap_head, buf, n);
				mmap_head += n;
				size -= n;
			}
		}
	}

	/* bloque TRIPLE-INDIRECTO: i_block[14] -> tabla -> tabla -> bloques */
	if (inode->i_block[14]) {
		disk_read(hd->device, (hd->part->s_lba * 512) + inode->i_block[14] * hd->blocksize, (char *) p, hd->blocksize);

		for (i = 0; i < hd->blocksize / 4 && p[i]; i++) {	/* 1er nivel: */
			disk_read(hd->device, (hd->part->s_lba * 512) + p[i] * hd->blocksize, (char *) pp, hd->blocksize);

			for (j = 0; j < hd->blocksize / 4 && pp[j]; j++) {	/* 2º nivel: */
				disk_read(hd->device, (hd->part->s_lba * 512) + pp[j] * hd->blocksize, (char *) ppp, hd->blocksize);

				for (k = 0; k < hd->blocksize / 4 && ppp[k]; k++) {	/* 3er nivel: el bloque de datos. */
					disk_read(hd->device, (hd->part->s_lba * 512) + ppp[k] * hd->blocksize, buf, hd->blocksize);

					n = ((size > hd->blocksize) ? hd->blocksize : size);
					memcpy(mmap_head, buf, n);
					mmap_head += n;
					size -= n;
				}
			}
		}
	}

	/* suelta todos los buffers temporales... */
	kfree(buf);
	kfree(p);
	kfree(pp);
	kfree(ppp);

	return mmap_base;		/* ...y devuelve el archivo entero. */
}