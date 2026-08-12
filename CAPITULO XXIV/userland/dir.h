/* dir.h — Entrada de directorio EXT2 y los tipos de archivo que usa el
 * usermodo (especialmente el shell al listar con "ls"). */

struct directory_entry {
	unsigned long inode;		/* nº de inodo (o 0 si no está ocupada). */
	short rec_len;			/* desplazamiento hasta la siguiente entrada. */
	unsigned char name_len;		/* longitud del nombre. */
	unsigned char type;		/* tipo de fichero. */
	char name;			/* (los datos del nombre van seguidos). */
} __attribute__ ((packed));


/* Códigos de tipo de fichero (dentro de las entradas de directorio): */
#define DT_UNKNOWN     0	/* tipo desconocido. */
#define DT_FIFO        1	/* fifo. */
#define DT_CHR         2	/* dispositivo de caracteres. */
#define DT_DIR         4	/* directorio. */
#define DT_BLK         6	/* bloque: dispositivo. */
#define DT_REG         8	/* archivo regular. */
#define DT_LNK         10	/* enlace simbólico. */
#define DT_SOCK        12	/* socket. */
#define DT_WHT         14	/* white-out. */