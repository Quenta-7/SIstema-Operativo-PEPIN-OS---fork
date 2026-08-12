/* file.c — Gestión de una "cache" de archivos que el núcleo mantiene como un
 * árbol de directorios (in-memory) a partir de la partición EXT2 (ext2.c).
 * init_root() crea la raíz "/"; get_dir_entries() carga los hijos de un
 * directorio; is_cached_leaf() busca un hijo ya cargado; y path_to_file()
 * resuelve una ruta (absoluta/"os relativa al cwd) a su struct file. */
#include "lib.h"
#include "list.h"
#include "kmalloc.h"
#define __FILE_C__
#include "file.h"
#include "process.h"


/*
 * init_root(): inicializa la estructura de archivo que describe la raíz "/".
 * Lee su inodo (enum 2), carga sus entradas (get_dir_entries) y le deja su
 * self como "padre". Devuelve el puntero f_root. */
struct file *init_root(struct disk *disk)
{
	struct file *fp;			/* el nodo raíz que se va a crear. */

	fp = (struct file *) kmalloc(sizeof(struct file));	/* pbr del nodo. */

	fp->name = (char *) kmalloc(sizeof("/"));	/* guarda el nombre... */
	strcpy(fp->name, "/");			/* ".../". */

	fp->disk = disk;			/* disco de trabajo. */
	fp->inum = EXT2_INUM_ROOT;		/* el inodo raíz es el 2. */
	fp->inode = ext2_read_inode(disk, fp->inum);	/* lee el inodo de "/". */
	fp->mmap = 0;				/* aún no leído el contenido. */
	fp->parent = fp;			/* la raíz se apunta a sí misma. */

	INIT_LIST_HEAD(&fp->leaf);		/* lista de hijos vacía... */
	get_dir_entries(fp);			/* ...y la rellena con los hijos. */

	INIT_LIST_HEAD(&fp->sibling);		/* la raíz no tiene hermanos. */

	return fp;
}

/* is_directory(): devuelve 1 si el fichero del argumento es un directorio
 * (comprobando el bit EXT2_S_IFDIR de su modo). */
int is_directory(struct file *fp)
{
	if (!fp->inode)				/* si aún no tenemos el inodo... */
		fp->inode = ext2_read_inode(fp->disk, fp->inum);	/* ...lo leemos de disco. */

	return (fp->inode->i_mode & EXT2_S_IFDIR) ? 1 : 0;	/* el bit de "directorio" del modo. */
}

/*
 * is_cached_leaf(): en el directorio del argumento, busca el fichero que se
 * nombra entre las "hojas" (hijos) que ya están en la cache. Devuelve el
 * struct file si existe, o NULL si no. */
struct file *is_cached_leaf(struct file *dir, char *filename)
{
	struct file *leaf;

	//// printk("DEBUG: is_cached_leaf(): looking for %s in %s\n", filename, dir->name);

	/* recorre todos los hijos empadronados del directorio: */
	list_for_each_entry(leaf, &dir->leaf, sibling){
		if (strcmp(leaf->name, filename) == 0)
			return leaf;		/* lo encontramos: lo devolvemos. */
	}

	return (struct file *) 0;		/* no está en cache. */
}

/*
 * get_dir_entries(): met a jour la liste des sous-repertoires du repertoire
 * passe en argument.
 */
int get_dir_entries(struct file *dir)
{
	struct directory_entry *dentry;
	struct file *leaf;
	u32 dsize;
	char *filename;
	int f_toclose;		

	//// printk("DEBUG: get_dir_entries(): look for %s leafs\n", dir->name);

	/* Le repertoire est-il dans le cache ? */
	if (!dir->inode) 
		dir->inode = ext2_read_inode(dir->disk, dir->inum);

	/* 
	 * Est-ce que le fichier est bien un repertoire ? 
	 * FIXME: on ne gere pas les liens symboliques
	 */
	if (!is_directory(dir)) {
		printk("get_dir_entries() error: %s is not a directory\n", dir->name);
		return -1;
	}

	/* 
	 * Si il n'est pas deja ouvert, on ouvre le repertoire pour le lire. Le
	 * flag f_toclose indique si il faut fermer le fichier apres lecture. 
	 */
	if (!dir->mmap) {
		dir->mmap = ext2_read_file(dir->disk, dir->inode);
		f_toclose = 1;
	} else {
		f_toclose = 0;
	}

	/* 
	 * Lecture de chaque entree du repertoire et creation de la structure
	 * correspondante si elle n'est pas dans le cache 
	 */
	dsize = dir->inode->i_size;			/* taille du repertoire */
	dentry = (struct directory_entry *) dir->mmap;

	while (dentry->inode && dsize) {
		filename = (char *) kmalloc(dentry->name_len + 1);
		memcpy(filename, &dentry->name, dentry->name_len);
		filename[dentry->name_len] = 0;

		//// printk("DEBUG: get_dir_entries(): reading inode %d: %s\n", dentry->inode, filename);

		/* 
		 * La feuille est ajoutee dans le cache de fichier (a moins qu'elle y soit deja).
		 * Note : les entrees '..' et '.' ne sont pas prises en compte.
		 */
		if (strcmp(".", filename) && strcmp("..", filename)) {

			if (!(leaf = is_cached_leaf(dir, filename))) {	

				//// printk("DEBUG: get_dir_entries(): create file struct for %s in cache\n", filename);

				leaf = (struct file *) kmalloc(sizeof(struct file));
				leaf->name = (char *) kmalloc(dentry->name_len + 1);
				strcpy(leaf->name, filename);

				leaf->disk = dir->disk;
				leaf->inum = dentry->inode;
				leaf->inode = 0;
				leaf->mmap = 0;
				leaf->parent = dir;
				INIT_LIST_HEAD(&leaf->leaf);
				list_add(&leaf->sibling, &dir->leaf);
			}
		}

		kfree(filename);

		/* Lecture de l'entree suivante */
		dsize -= dentry->rec_len;
		dentry = (struct directory_entry *) ((char *) dentry + dentry->rec_len);
	}

	if (f_toclose == 1) {
		kfree(dir->mmap);
		dir->mmap = 0;
	}

	return 0;
}

/*
 * path_to_file(): renvoit la structure de fichier, dans le cache, associee au
 * chemin en argument.
 */
struct file *path_to_file(char *path)
{
	char *name, *beg_p, *end_p;
	struct file *fp;

	//// printk("DEBUG: path_to_file(): searching file struct for %s\n", path);

	/* Chemin relatif ou absolu */
	if (path[0] != '/')
		fp = current->pwd;
	 else
		fp = f_root;

	/* 
	 * Analyse du chemin. 
	 * Note : 
	 * -  beg_p pointe sur le debut de mot
	 * -  end_p pointe sur la fin
	 */
	beg_p = path;
	while (*beg_p == '/')
		beg_p++;
	end_p = beg_p + 1;

	while (*beg_p != 0) {	
		/* Est-ce que le fichier courant est bien un repertoire */
		if (!fp->inode)
			fp->inode = ext2_read_inode(fp->disk, fp->inum);

		if (!is_directory(fp))
			return (struct file *) 0;

		/* Extraction du nom du sous-repertoire */
		while (*end_p != 0 && *end_p != '/')
			end_p++;
		name = (char *) kmalloc(end_p - beg_p + 1);
		memcpy(name, beg_p, end_p - beg_p);
		name[end_p - beg_p] = 0;

		if (strcmp("..", name) == 0) {		/* '..' */
			fp = fp->parent;
		} else if (strcmp(".", name) == 0) {	/* '.' */
			/* nop */
		} else {
			get_dir_entries(fp);
			if (!(fp = is_cached_leaf(fp, name))) {
				kfree(name);
				return (struct file *) 0;
			}
		}

		beg_p = end_p;
		while (*beg_p == '/')
			beg_p++;
		end_p = beg_p + 1;

		kfree(name);
	}

	return fp;
}
