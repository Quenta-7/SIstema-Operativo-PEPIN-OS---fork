/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/ext2.h
 * Descripción: Estructuras de datos y constantes principales para la gestión
 *              del sistema de archivos Ext2 (Superbloque, Descriptores de Grupo,
 *              Inodos, Entradas de Directorio).
 * ==============================================================================
 */

#ifndef __EXT2_H__
#define __EXT2_H__

#include "types.h"

/*
 * Estructura del Superbloque de Ext2 (almacenado a partir del byte 1024 del disco).
 * Describe la configuración general e información del volumen.
 */
struct ext2_super_block {
	u32 s_inodes_count;	     /* Cantidad total de inodos en el sistema de archivos */
	u32 s_blocks_count;	     /* Cantidad total de bloques en el sistema de archivos */
	u32 s_r_blocks_count;	     /* Cantidad total de bloques reservados para el superusuario */
	u32 s_free_blocks_count;   /* Cantidad de bloques libres */
	u32 s_free_inodes_count;   /* Cantidad de inodos libres */
	u32 s_first_data_block;    /* ID del primer bloque de datos (generalmente 1) */
	u32 s_log_block_size;	     /* Tamaño de bloque = 1024 << s_log_block_size */
	u32 s_log_frag_size;	     /* Tamaño del fragmento (usado para calcular fragmentación) */
	u32 s_blocks_per_group;    /* Número de bloques por grupo de bloques */
	u32 s_frags_per_group;     /* Número de fragmentos por grupo */
	u32 s_inodes_per_group;    /* Número de inodos por grupo */
	u32 s_mtime;		     /* Fecha/hora del último montaje */
	u32 s_wtime;		     /* Fecha/hora de la última escritura */
	u16 s_mnt_count;	     /* Conteo de montajes desde la última verificación completa */
	u16 s_max_mnt_count;	     /* Conteo máximo de montajes permitidos antes de fsck */
	u16 s_magic;		     /* Firma mágica del sistema de archivos (debe ser 0xEF53) */
	u16 s_state;		     /* Estado del sistema de archivos (limpio / errores) */
	u16 s_errors;		     /* Comportamiento al detectar errores */
	u16 s_minor_rev_level;	     /* Nivel de revisión menor */
	u32 s_lastcheck;	     /* Fecha/hora de la última verificación */
	u32 s_checkinterval;	     /* Intervalo máximo entre verificaciones */
	u32 s_creator_os;	     /* Identificador del SO creador (5 = Linux) */
	u32 s_rev_level;	     /* Nivel de revisión (0 o 1) */
	u16 s_def_resuid;	     /* UID por defecto para bloques reservados */
	u16 s_def_resgid;	     /* GID por defecto para bloques reservados */
	u32 s_first_ino;	     /* Primer inodo utilizable para archivos estándar */
	u16 s_inode_size;	     /* Tamaño de la estructura de inodo */
	u16 s_block_group_nr;	     /* Número de grupo de bloques que alberga este superbloque */
	u32 s_feature_compat;      /* Características compatibles habilitadas */
	u32 s_feature_incompat;    /* Características incompatibles */
	u32 s_feature_ro_compat;   /* Características de solo lectura compatibles */
	u8 s_uuid[16];		     /* Identificador único universal del volumen (UUID) */
	char s_volume_name[16];	     /* Nombre del volumen */
	char s_last_mounted[64];   /* Última ruta donde fue montado el sistema */
	u32 s_algo_bitmap;	     /* Algoritmo de compresión utilizado */
	u8 s_padding[820];         /* Relleno para mantener alineación */
} __attribute__ ((packed));

/*
 * Estructura interna para representar las propiedades del disco y volumen Ext2 montado.
 */
struct disk {
	int device;                    /* Número de dispositivo/unidad de disco */
	struct ext2_super_block *sb;   /* Puntero a la estructura del superbloque */
	u32 blocksize;                 /* Tamaño del bloque en bytes (ej. 1024) */
	u16 groups;		       /* Cantidad total de grupos de bloques */
	struct ext2_group_desc *gd;    /* Puntero a la tabla de descriptores de grupo */
};

/*
 * Estructura Descriptor de Grupo de Bloques (Block Group Descriptor).
 * Contiene las ubicaciones de mapas de bits y tablas de inodos de cada grupo.
 */
struct ext2_group_desc {
	u32 bg_block_bitmap;	     /* Bloque que contiene el mapa de bits de bloques */
	u32 bg_inode_bitmap;	     /* Bloque que contiene el mapa de bits de inodos */
	u32 bg_inode_table;	     /* Bloque inicial de la tabla de inodos del grupo */
	u16 bg_free_blocks_count;   /* Conteo de bloques libres en este grupo */
	u16 bg_free_inodes_count;   /* Conteo de inodos libres en este grupo */
	u16 bg_used_dirs_count;	     /* Conteo de inodos asignados a directorios */
	u16 bg_pad;		     /* Relleno para alinear a 32 bits */
	u32 bg_reserved[3];	     /* Espacio reservado para expansión futura */
} __attribute__ ((packed));

/*
 * Estructura del Inodo de Ext2.
 * Representa la metadata de un archivo o directorio en el disco.
 */
struct ext2_inode {
	u16 i_mode;		/* Modo del archivo (tipo y derechos de acceso) */
	u16 i_uid;              /* ID del propietario (User ID) */
	u32 i_size;             /* Tamaño del archivo en bytes */
	u32 i_atime;            /* Fecha/hora del último acceso */
	u32 i_ctime;            /* Fecha/hora de creación / modificación de metadata */
	u32 i_mtime;            /* Fecha/hora de última modificación de contenido */
	u32 i_dtime;            /* Fecha/hora de eliminación del archivo */
	u16 i_gid;              /* ID del grupo (Group ID) */
	u16 i_links_count;      /* Conteo de enlaces duros hacia este inodo */
	u32 i_blocks;		/* Número de bloques de 512 bytes asignados */
	u32 i_flags;            /* Banderas específicas del inodo */
	u32 i_osd1;             /* Reservado para SO específico */

	/*
	 * Punteros a bloques de datos:
	 * [0]  -> [11] : Direcciones de bloques de datos directos
	 * [12]        : Bloque indirecto simple
	 * [13]        : Bloque indirecto doble
	 * [14]        : Bloque indirecto triple
	 */
	u32 i_block[15];

	u32 i_generation;       /* Número de generación del archivo (NFS) */
	u32 i_file_acl;         /* Lista de control de acceso para archivos */
	u32 i_dir_acl;          /* Lista de control de acceso para directorios */
	u32 i_faddr;            /* Dirección de fragmento */
	u8 i_osd2[12];          /* Reservado para SO específico */
} __attribute__ ((packed));

/*
 * Estructura de una entrada dentro de un directorio Ext2.
 */
struct directory_entry {
	u32 inode;		/* Número de inodo apuntado (0 si está no usado) */
	u16 rec_len;		/* Longitud total del registro de este directorio */
	u8 name_len;		/* Longitud del nombre del archivo */
	u8 file_type;           /* Tipo de archivo */
	char name;              /* Inicio de la cadena del nombre de archivo */
} __attribute__ ((packed));


/* Máscaras de comportamiento ante errores en el Superbloque */
#define	EXT2_ERRORS_CONTINUE	1
#define	EXT2_ERRORS_RO		2
#define	EXT2_ERRORS_PANIC	3
#define	EXT2_ERRORS_DEFAULT	1

/* Máscaras de tipo de archivo y permisos para i_mode */
#define	EXT2_S_IFMT	0xF000	/* Máscara de formato */
#define	EXT2_S_IFSOCK	0xC000	/* Sockets */
#define	EXT2_S_IFLNK	0xA000	/* Enlaces simbólicos */
#define	EXT2_S_IFREG	0x8000	/* Archivos regulares */
#define	EXT2_S_IFBLK	0x6000	/* Dispositivos de bloque */
#define	EXT2_S_IFDIR	0x4000	/* Directorios */
#define	EXT2_S_IFCHR	0x2000	/* Dispositivos de caracteres */
#define	EXT2_S_IFIFO	0x1000	/* FIFOs */

#define	EXT2_S_ISUID	0x0800	/* Bit SUID (set user ID) */
#define	EXT2_S_ISGID	0x0400	/* Bit SGID (set group ID) */
#define	EXT2_S_ISVTX	0x0200	/* Sticky bit */
#define	EXT2_S_IRWXU	0x01C0	/* Permisos completos de usuario */
#define	EXT2_S_IRUSR	0x0100	/* Permiso de lectura para usuario */
#define	EXT2_S_IWUSR	0x0080	/* Permiso de escritura para usuario */
#define	EXT2_S_IXUSR	0x0040	/* Permiso de ejecución para usuario */
#define	EXT2_S_IRWXG	0x0038	/* Permisos completos de grupo */
#define	EXT2_S_IRGRP	0x0020	/* Permiso de lectura para grupo */
#define	EXT2_S_IWGRP	0x0010	/* Permiso de escritura para grupo */
#define	EXT2_S_IXGRP	0x0008	/* Permiso de ejecución para grupo */
#define	EXT2_S_IRWXO	0x0007	/* Permisos completos para otros */
#define	EXT2_S_IROTH	0x0004	/* Permiso de lectura para otros */
#define	EXT2_S_IWOTH	0x0002	/* Permiso de escritura para otros */
#define	EXT2_S_IXOTH	0x0001	/* Permiso de ejecución para otros */

/* Prototipos de funciones para el manejo del sistema de archivos Ext2 */
struct disk *ext2_get_disk_info(int drive);
struct ext2_super_block *ext2_read_sb(int drive);
struct ext2_group_desc *ext2_read_gd(struct disk *hd);

struct ext2_inode *ext2_read_inode(struct disk *hd, int inode_num);
char *ext2_read_file(struct disk *hd, struct ext2_inode *inode);

#endif /* __EXT2_H__ */
