#include "ext2.h"

struct file {
	struct disk *disk;
	u32 inum;		/* inode number */
	char *name;		/* file name */
	struct ext2_inode *inode;
	char *mmap;		/* buffer (if opened) */
	int opened;		/* number of process that have opened the file */
	struct file *parent;	/* parent directory */
	struct file *leaf;	/* child files linked list */
	struct file *next;	/* sibling */
	struct file *prev;	/* sibling */
};

struct open_file {
	struct file *file;	/* descripteur de fichier */
	u32 ptr;		/* pointeur de lecture dans le fichier */
	struct open_file *next;
};

#ifdef __FILE_C__
struct file *f_root;		/* root file : "/" */
#else
extern struct file *f_root;
#endif


struct file *init_root(struct disk *);
int is_directory(struct file *);
struct file *is_cached_leaf(struct file *, char *);
struct file *get_dir_entries(struct file *);
struct file *path_to_file(char *);
