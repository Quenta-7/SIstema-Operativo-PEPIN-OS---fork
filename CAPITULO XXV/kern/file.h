/* file.h — Descripción del árbol de directorios/archivos que el núcleo
 * mantiene en memoria (cache), a partir de la partición EXT2. "struct file"
 * representa un nodo del árbol (archivo o directorio), de modo que se puede
 * navegar con parent/leaf/sibling. "struct open_file" representa un archivo
 * ABIERTO por un proceso (descriptor: archivo + puntero de lectura). El
 * "f_root" apunta a la raíz "/". */

#ifndef _FILE_H
#define _FILE_H
#include "ext2.h"

struct file {			/* nodo del árbol de directorios: */
	struct disk *disk;	/* disco de donde proviene. */
	u32 inum;		/* número de inodo. */
	char *name;		/* nombre del fichero. */
	struct ext2_inode *inode;	/* la estructura del inodo (ya leída). */
	char *mmap;			/* buffer con el contenido (si está abierto). */
	int opened;			/* nº de procesos que han abierto el fichero. */

	struct file *parent;		/* directorio padre. */
	struct list_head leaf;		/* lista enlazada de los archivos/ hijos. */
	struct list_head sibling;	/* lista de "hermanos" (el mismo padre). */
};

/* Un archivo abierto por un proceso: */
struct open_file {
	struct file *file;		/* descriptor de fichero. */
	u32 ptr;			/* puntero de lectura dentro del fichero. */
	struct open_file *next;	/* cadena de ficheros abiertos. */
};

#ifdef __FILE_C__		/* así se instancia SOLO en file.c: */
struct file *f_root;		/* raíz del árbol: "/" */
#else
extern struct file *f_root;
#endif


struct file *init_root(struct disk *);	/* lee y arma el árbol desde la raíz. */
int is_directory(struct file *);	/* ¿es un directorio? */
struct file *is_cached_leaf(struct file *, char *);	/* busca un hijo en cache. */
int get_dir_entries(struct file *);	/* carga la lista de hijos de un directorio. */
struct file *path_to_file(char *);	/* resuelve una ruta "/a/b/c" a su struct file. */

#endif /* _FILE_H */
