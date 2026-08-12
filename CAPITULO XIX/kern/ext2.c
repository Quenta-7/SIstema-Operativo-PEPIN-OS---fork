/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/ext2.c
 * Descripción: Implementación del controlador de lectura para el sistema de
 *              archivos Linux Ext2 (Superbloque, Descriptores de Grupo, Inodos,
 *              bloques directos e indirecciones simples, dobles y triples).
 * ==============================================================================
 */

#include "ext2.h"
#include "disk.h"
#include "kmalloc.h"
#include "lib.h"

/*
 * Obtiene toda la información necesaria del disco con sistema de archivos EXT2.
 * Lee el Superbloque, calcula el tamaño de bloque, el número de grupos
 * y carga la Tabla de Descriptores de Grupo.
 */
struct disk *ext2_get_disk_info(int device)
{
	int i, j;
	struct disk *hd;

	/* Reservar memoria para la estructura del disco */
	hd = (struct disk *) kmalloc(sizeof(struct disk));

	/* Guardar el identificador del dispositivo */
	hd->device = device;

	/* Leer el Superbloque del sistema de archivos */
	hd->sb = ext2_read_sb(device);

	/* Calcular el tamaño real de un bloque.
	   Fórmula de EXT2:
	   blocksize = 1024 * 2^(s_log_block_size) */
	hd->blocksize = 1024 << hd->sb->s_log_block_size;

	/* Calcular cuántos grupos de bloques existen */
	i = (hd->sb->s_blocks_count / hd->sb->s_blocks_per_group) +
	    ((hd->sb->s_blocks_count % hd->sb->s_blocks_per_group) ? 1 : 0);

	/* Calcular cuántos grupos de inodos existen */
	j = (hd->sb->s_inodes_count / hd->sb->s_inodes_per_group) +
	    ((hd->sb->s_inodes_count % hd->sb->s_inodes_per_group) ? 1 : 0);

	/* El número total de grupos será el mayor entre ambos */
	hd->groups = (i > j) ? i : j;

	/* Leer la Tabla de Descriptores de Grupo */
	hd->gd = ext2_read_gd(hd);

	return hd;
}

/*
 * Lee el Superbloque del sistema de archivos EXT2.
 * El Superbloque siempre comienza en el byte 1024 del disco.
 */
struct ext2_super_block *ext2_read_sb(int device)
{
	struct ext2_super_block *sb;

	/* Reservar memoria para almacenar el Superbloque */
	sb = (struct ext2_super_block *) kmalloc(sizeof(struct ext2_super_block));

	/* Leer el Superbloque desde el disco */
	disk_read(device, 1024, (char *) sb, sizeof(struct ext2_super_block));

	return sb;
}

/*
 * Lee todos los Descriptores de Grupo del sistema de archivos.
 * Cada grupo posee información como:
 *  - Bloque del bitmap
 *  - Tabla de inodos
 *  - Bloques libres
 *  - Inodos libres
 */
struct ext2_group_desc *ext2_read_gd(struct disk *hd)
{
	struct ext2_group_desc *gd;
	int offset, gd_size;

	/* Determinar dónde comienzan los descriptores.
	   Si el bloque mide 1024 bytes comienzan en 2048,
	   caso contrario comienzan en el segundo bloque. */
	offset = (hd->blocksize == 1024) ? 2048 : hd->blocksize;

	/* Calcular el tamaño total de la tabla */
	gd_size = hd->groups * sizeof(struct ext2_group_desc);

	/* Reservar memoria para todos los descriptores */
	gd = (struct ext2_group_desc *) kmalloc(gd_size);

	/* Leer toda la tabla desde el disco */
	disk_read(hd->device, offset, (char *) gd, gd_size);

	return gd;
}

/*
 * Lee un inodo específico dado su número.
 * Los inodos contienen la información del archivo:
 * tamaño, permisos, bloques de datos, fechas, etc.
 */
struct ext2_inode *ext2_read_inode(struct disk *hd, int i_num)
{
	int gr_num, index, offset;
	struct ext2_inode *inode;

	/* Reservar memoria para el inodo */
	inode = (struct ext2_inode *) kmalloc(sizeof(struct ext2_inode));

	/* Calcular en qué grupo se encuentra el inodo */
	gr_num = (i_num - 1) / hd->sb->s_inodes_per_group;

	/* Calcular la posición del inodo dentro del grupo */
	index = (i_num - 1) % hd->sb->s_inodes_per_group;

	/* Calcular el desplazamiento físico del inodo en el disco */
	offset =
	    hd->gd[gr_num].bg_inode_table * hd->blocksize +
	    index * hd->sb->s_inode_size;

	/* Leer el inodo desde el disco */
	disk_read(hd->device, offset, (char *) inode,
	          sizeof(struct ext2_inode));

	return inode;
}

/*
 * Lee completamente un archivo utilizando la información
 * almacenada en su inodo.
 *
 * Soporta:
 *  - Bloques directos
 *  - Indirectos simples
 *  - Indirectos dobles
 *  - Indirectos triples
 */
char *ext2_read_file(struct disk *hd, struct ext2_inode *inode)
{
	char *mmap_base, *mmap_head, *buf;

	int *p, *pp, *ppp;
	int i, j, k;
	int n, size;

	/* Buffer temporal para leer un bloque */
	buf = (char *) kmalloc(hd->blocksize);

	/* Buffers para almacenar tablas de punteros */
	p   = (int *) kmalloc(hd->blocksize);
	pp  = (int *) kmalloc(hd->blocksize);
	ppp = (int *) kmalloc(hd->blocksize);

	/* Obtener el tamaño total del archivo */
	size = inode->i_size;

	/* Reservar memoria suficiente para almacenar
	   el contenido completo del archivo */
	mmap_head = mmap_base = kmalloc(size);

	/****************************************************************
	 * BLOQUES DIRECTOS
	 *
	 * Los primeros 12 punteros del inodo apuntan
	 * directamente a bloques de datos.
	 ****************************************************************/
	for (i = 0; i < 12 && inode->i_block[i]; i++)
	{
		/* Leer el bloque */
		disk_read(hd->device,
		          inode->i_block[i] * hd->blocksize,
		          buf,
		          hd->blocksize);

		/* Cantidad de bytes a copiar */
		n = ((size > hd->blocksize) ? hd->blocksize : size);

		/* Copiar al buffer final */
		memcpy(mmap_head, buf, n);

		/* Avanzar el puntero */
		mmap_head += n;

		/* Reducir el tamaño restante */
		size -= n;
	}

	/****************************************************************
	 * BLOQUE INDIRECTO SIMPLE
	 *
	 * El puntero i_block[12] apunta a un bloque que contiene
	 * una lista de direcciones de bloques de datos.
	 ****************************************************************/
	if (inode->i_block[12])
	{
		/* Leer la tabla de punteros */
		disk_read(hd->device,
		          inode->i_block[12] * hd->blocksize,
		          (char *) p,
		          hd->blocksize);

		for (i = 0; i < hd->blocksize / 4 && p[i]; i++)
		{
			/* Leer el bloque de datos */
			disk_read(hd->device,
			          p[i] * hd->blocksize,
			          buf,
			          hd->blocksize);

			n = ((size > hd->blocksize) ? hd->blocksize : size);

			memcpy(mmap_head, buf, n);

			mmap_head += n;
			size -= n;
		}
	}

	/****************************************************************
	 * BLOQUE INDIRECTO DOBLE
	 *
	 * i_block[13] apunta a una tabla de punteros.
	 * Cada entrada apunta a otra tabla de punteros,
	 * la cual finalmente apunta a bloques de datos.
	 ****************************************************************/
	if (inode->i_block[13])
	{
		disk_read(hd->device,
		          inode->i_block[13] * hd->blocksize,
		          (char *) p,
		          hd->blocksize);

		for (i = 0; i < hd->blocksize / 4 && p[i]; i++)
		{
			/* Leer segunda tabla */
			disk_read(hd->device,
			          p[i] * hd->blocksize,
			          (char *) pp,
			          hd->blocksize);

			for (j = 0; j < hd->blocksize / 4 && pp[j]; j++)
			{
				/* Leer bloque de datos */
				disk_read(hd->device,
				          pp[j] * hd->blocksize,
				          buf,
				          hd->blocksize);

				n = ((size > hd->blocksize) ?
				     hd->blocksize : size);

				memcpy(mmap_head, buf, n);

				mmap_head += n;
				size -= n;
			}
		}
	}

	/****************************************************************
	 * BLOQUE INDIRECTO TRIPLE
	 *
	 * i_block[14] apunta a una tabla de punteros.
	 * Cada entrada apunta a otra tabla.
	 * Cada una de esas apunta a una tercera tabla.
	 * Finalmente la tercera apunta a bloques de datos.
	 ****************************************************************/
	if (inode->i_block[14])
	{
		disk_read(hd->device,
		          inode->i_block[14] * hd->blocksize,
		          (char *) p,
		          hd->blocksize);

		for (i = 0; i < hd->blocksize / 4 && p[i]; i++)
		{
			disk_read(hd->device,
			          p[i] * hd->blocksize,
			          (char *) pp,
			          hd->blocksize);

			for (j = 0; j < hd->blocksize / 4 && pp[j]; j++)
			{
				disk_read(hd->device,
				          pp[j] * hd->blocksize,
				          (char *) ppp,
				          hd->blocksize);

				for (k = 0; k < hd->blocksize / 4 && ppp[k]; k++)
				{
					/* Leer bloque final de datos */
					disk_read(hd->device,
					          ppp[k] * hd->blocksize,
					          buf,
					          hd->blocksize);

					n = ((size > hd->blocksize) ?
					     hd->blocksize : size);

					memcpy(mmap_head, buf, n);

					mmap_head += n;
					size -= n;
				}
			}
		}
	}

	/* Liberar memoria temporal */
	kfree(buf);
	kfree(p);
	kfree(pp);
	kfree(ppp);

	/* Devolver el contenido completo del archivo */
	return mmap_base;
}