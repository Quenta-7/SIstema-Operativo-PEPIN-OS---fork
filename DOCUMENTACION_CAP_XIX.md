# Documentación: Capítulo XIX del Proyecto PEPIN

> **Proyecto:** PEPIN — Pequeño Sistema Operativo Educativo  
> **Fecha:** 2026-07-23  
> **Alcance:** Capítulo XIX — Soporte de Lectura para Sistemas de Archivos Ext2

---

## 1. Introducción y Arquitectura del Capítulo XIX

El **Capítulo XIX** representa un hito fundamental en la evolución de PEPIN OS: la transición del acceso al disco en bruto (raw blocks) al soporte de un **sistema de archivos estructurado (Ext2)**. 

En el capítulo anterior (Capítulo XVIII), el kernel adquirió la capacidad de comunicarse con un disco duro/disquete IDE real usando E/S programada (PIO) para leer y escribir sectores completos de 512 bytes. Sin embargo, los programas de usuario no pueden operar de forma práctica leyendo sectores numerados físicamente. En este capítulo, se implementa un **controlador de solo lectura para Ext2** en el kernel, sentando las bases para cargar binarios ejecutables, archivos de configuración o datos estructurados directamente desde el disco.

### Objetivos del Capítulo
- **Lectura no Alineada**: Desarrollar una función que permita leer cualquier número de bytes desde cualquier desplazamiento de byte del disco, abstrayendo la restricción física de sectores de 512 bytes.
- **Parseo de Estructuras Ext2**: Leer e interpretar las estructuras críticas del sistema de archivos: el **Superbloque**, la **Tabla de Descriptores de Grupo**, y los **Inodes**.
- **Direccionamiento de Bloques de Datos**: Implementar la resolución de bloques de datos en un inode, dando soporte a bloques directos, indirectos simples, indirectos dobles e indirectos triples.
- **Prueba e Integración**: Configurar el arranque del kernel para que monte el disco, busque un archivo específico a través de su número de inode, lea su contenido y lo muestre en pantalla antes de detener el procesador.

---

## 2. Estructura y Metadatos de Ext2 en PEPIN

El sistema de archivos Ext2 divide el almacenamiento disponible en bloques lógicos de tamaño uniforme (típicamente 1024, 2048 o 4096 bytes). Para la administración, estos bloques se agrupan en **Grupos de Bloques**. La estructura general del disco se esquematiza a continuación:

```text
+-------------+------------------+------------------+     +------------------+
|  Boot Block |  Block Group 0   |  Block Group 1   | ... |  Block Group N   |
|  (1024 B)   |                  |                  |     |                  |
+-------------+------------------+------------------+     +------------------+
                     |
                     v
  +------------------+------------------+------------------+------------------+------------------+
  |  Super Block     | Group Descriptor | Block & Inode    | Inode Table      | Data Blocks      |
  |  (1024 bytes)    | Table (GDT)      | Bitmaps          | (Estructuras     | (Archivos y      |
  |                  |                  |                  |  ext2_inode)     |  Directorios)    |
  +------------------+------------------+------------------+------------------+------------------+
```

### Conceptos Clave de Ext2
1. **Superbloque (`struct ext2_super_block`)**: Contiene la configuración global del sistema. Se encuentra siempre en el desplazamiento (offset) **1024** (bloque 1 si el tamaño del bloque es de 1024 bytes, o al principio del bloque 0 de otra forma). Almacena el número mágico `0xEF53` y el tamaño del bloque, el cual se calcula con la fórmula:
   $$\text{BlockSize} = 1024 \ll \text{s\_log\_block\_size}$$
2. **Descriptor de Grupo (`struct ext2_group_desc`)**: Define la ubicación física dentro de cada grupo para las estructuras administrativas. Especialmente importante es `bg_inode_table`, que indica en qué bloque comienza la tabla de inodes del grupo.
3. **Inode (`struct ext2_inode`)**: Contiene los metadatos de un archivo (permisos, tamaño en bytes, etc.) y un arreglo de 15 entradas (`i_block`) que apuntan a los bloques de datos físicos.

---

## 3. Análisis de Código del Subsistema de Disco y Ext2

El código del Capítulo XIX añade abstracción y lógica en los siguientes archivos principales:

### 3.1 Abstracción de Lectura: [disk.c](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XIX/kern/disk.c)

Para soportar la lectura de metadatos (que pueden medir pocos bytes y estar ubicados en cualquier offset), se introduce la función `disk_read`:

```c
int disk_read(int drive, int offset, char *buf, int count)
{
	char *bl_buffer;
	int bl_begin, bl_end, blocks;

	bl_begin = offset / 512;
	bl_end = (offset + count) / 512;
	blocks = bl_end - bl_begin + 1;

	bl_buffer = (char *) kmalloc(blocks * 512);

	bl_read(drive, bl_begin, blocks, bl_buffer);
	memcpy(buf, (char *) (bl_buffer + offset % 512), count);

	kfree(bl_buffer);

	return count;
}
```
*   **`bl_begin` / `bl_end`**: Determinan los sectores físicos (bloques de 512 bytes del disco) que abarcan el rango de bytes solicitado.
*   **`kmalloc(blocks * 512)`**: Reserva un búfer intermedio alineado con el tamaño del sector.
*   **`memcpy`**: Extrae exactamente los bytes requeridos y los copia al destino, sumando el desplazamiento residual (`offset % 512`).

---

### 3.2 Lógica del Controlador: [ext2.c](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XIX/kern/ext2.c)

#### 1. Lectura del Superbloque y Descriptores de Grupo
*   **`ext2_read_sb(int device)`**: Lee el superbloque ubicado en el offset fijo de 1024 bytes.
*   **`ext2_read_gd(struct disk *hd)`**: Lee la tabla de descriptores de grupo. Dependiendo del tamaño del bloque, calcula si se ubica en el offset 2048 o en el bloque siguiente al superbloque.
*   **`ext2_get_disk_info(int device)`**: Construye la estructura en memoria `struct disk`, recopilando el superbloque, calculando el tamaño de bloque real, calculando el número total de grupos y leyendo todos los descriptores de grupo.

#### 2. Lectura y Ubicación de un Inode: `ext2_read_inode()`
Dado un número de inode (`i_num`), la función calcula su posición física exacta en el disco:
```c
struct ext2_inode *ext2_read_inode(struct disk *hd, int i_num)
{
	int gr_num, index, offset;
	struct ext2_inode *inode;

	inode = (struct ext2_inode *) kmalloc(sizeof(struct ext2_inode));

	/* Determina a qué grupo pertenece el inode */
	gr_num = (i_num - 1) / hd->sb->s_inodes_per_group;

	/* Determina el índice local dentro del grupo */
	index = (i_num - 1) % hd->sb->s_inodes_per_group;

	/* Calcula el offset de byte en el disco usando la tabla de inodes */
	offset = hd->gd[gr_num].bg_inode_table * hd->blocksize + index * hd->sb->s_inode_size;

	/* Lee la estructura directamente del disco */
	disk_read(hd->device, offset, (char *) inode, hd->sb->s_inode_size);

	return inode;
}
```

#### 3. Lectura de Archivos e Indirección: `ext2_read_file()`
El arreglo `i_block[15]` del inode contiene punteros a los bloques de datos. Para reconstruir el archivo completo en memoria (`mmap_base`), la función `ext2_read_file` recorre estos punteros:
- **Bloques 0 a 11**: Bloques directos. La función lee el bloque `i_block[i]` directamente a memoria.
- **Bloque 12 (Indirecto Simple)**: Lee un bloque intermedio `i_block[12]` que contiene un arreglo de enteros de 32 bits (punteros a bloques) y lee secuencialmente cada bloque apuntado.
- **Bloque 13 (Indirecto Doble)**: Dos bucles anidados resuelven los punteros intermedios para leer los bloques de datos correspondientes.
- **Bloque 14 (Indirecto Triple)**: Tres bucles anidados resuelven los punteros intermedios en caso de archivos muy extensos.

---

### 3.3 Integración en el Núcleo: [kernel.c](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XIX/kern/kernel.c)

En la función principal `kmain`, se elimina el código del Capítulo XVIII que realizaba lecturas y escrituras arbitrarias de prueba en el sector 2 del disco y se integra la lectura de Ext2:

```c
{
    char *mmap;
    int i;
    struct disk *hd;
    struct ext2_inode *inode;

    kattr = 0x47;
    printk("\nTesting Ext2\n");
    kattr = 0x07;

    /* 1. Inicialización y lectura de metadatos */
    hd = ext2_get_disk_info(0);

    /* 2. Impresión de estadísticas básicas de grupo */
    kattr = 0x0E;
    printk("Group descriptor info for group[0]:\n");
    kattr = 0x07;
    printk("free blocks: %d, free inodes: %d\n",
         hd->gd[0].bg_free_blocks_count, hd->gd[0].bg_free_inodes_count);

    /* 3. Lectura de un Inode de prueba (Inode 14) */
    kattr = 0x0E;
    printk("Infos about inode 14:\n");
    kattr = 0x07;
    inode = ext2_read_inode(hd, 14);
    printk("i_mode: %4x, i_uid: %d, i_gid: %d, i_size:%d, i_links_count:%d\n",
         inode->i_mode, inode->i_uid, inode->i_gid, inode->i_size, inode->i_links_count);

    /* 4. Lectura e impresión del contenido del archivo */
    kattr = 0x0E;
    printk("File content (inode 14) :\n");
    kattr = 0x07;
    mmap = ext2_read_file(hd, inode);
    for (i = 0; i < inode->i_size; i++)
        putcar(mmap[i]);
    printk("\n");

    hide_cursor();
    asm("hlt");
}
```

---

## 4. Flujo de Resolución de Bloques e Indirección

Cuando se solicita el contenido del archivo con `ext2_read_file()`, el kernel sigue el esquema jerárquico de direccionamiento de Ext2:

```mermaid
graph TD
    Inode[ext2_inode.i_block] -->|"[0..11]"| Direct["Bloques Directos (0 - 11)<br/>Contienen Datos"]
    Inode -->|"[12]"| Indirect1["Indirecto Simple<br/>Bloque de Punteros"]
    Inode -->|"[13]"| Indirect2["Indirecto Doble<br/>Bloque de Punteros a Punteros"]
    Inode -->|"[14]"| Indirect3["Indirecto Triple<br/>Bloque de Punteros a Punteros a Punteros"]

    Direct -->|Lectura Directa| RAM["Búfer Contiguo en RAM (mmap_base)"]
    Indirect1 -->|Resuelve 1 Nivel| RAM
    Indirect2 -->|Resuelve 2 Niveles| RAM
    Indirect3 -->|Resuelve 3 Niveles| RAM
```

---

## 5. Diferencias entre el Capítulo XVIII y el Capítulo XIX

| Característica | Capítulo XVIII | Capítulo XIX |
|----------------|----------------|--------------|
| **Capa de Abstracción de Disco** | Lecturas y escrituras rígidas a nivel de sectores enteros (512 bytes) | Abstracción de desplazamiento libre por byte mediante `disk_read()` |
| **Soporte de Sistemas de Archivos** | Inexistente (E/S a nivel de disco físico en crudo) | **Ext2** de solo lectura (Superbloques, Descriptores de Grupo, Inodes) |
| **Asignación Dinámica de Memoria** | Usada solo para tareas / paginación del kernel | Usada dinámicamente para cargar archivos (`ext2_read_file()`) y búferes de alineación |
| **Prueba en `kmain`** | Escribe `"Hello world\n"` en el sector 2 y luego lo lee | Monta el disco `0`, lee metadatos e imprime el contenido de texto del **inode 14** |

---

## 6. Instrucciones para la Compilación y Simulación

### 6.1 Preparación de la Imagen de Disco Ext2
Para que el kernel pueda leer el inode 14, se debe disponer de una imagen de disquete o disco formateada en Ext2 y que contenga un archivo en dicha ubicación. El archivo [00README](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XIX/00README) detalla los pasos para recrear una imagen:

```bash
# 1. Crear una imagen de disquete de 1.44 MB llena de ceros
dd if=/dev/zero of=floppyA bs=1024 count=1440

# 2. Formatear la imagen con un sistema de archivos Ext2
mkfs.ext2 floppyA

# 3. Montar la imagen usando un dispositivo de loopback
sudo mkdir -p /mnt/loop
sudo mount -o loop -t ext2 floppyA /mnt/loop

# 4. Configurar GRUB (si se desea arrancar mediante GRUB en disquete)
sudo mkdir -p /mnt/loop/grub
sudo cp /boot/grub/stage* /mnt/loop/grub/

# 5. Escribir el archivo de configuración de GRUB en la imagen
sudo bash -c 'cat > /mnt/loop/grub/menu.lst << EOF
title=Pepin
root (fd0)
kernel /kernel
boot
EOF'

# 6. Copiar el kernel recién compilado a la raíz de la imagen
sudo cp kern/kernel /mnt/loop/

# 7. Desmontar la imagen
sudo umount /mnt/loop
```

### 6.2 Comandos de Compilación e Inicio de la Simulación

1.  **Limpiar compilaciones previas**:
    ```bash
    cd "/home/quentasi/Escritorio/PEPIN/CAPITULO XIX"
    make clean
    ```
2.  **Compilar el kernel**:
    El Makefile compilará `ext2.c` y lo enlazará en el ejecutable ELF final `kern/kernel`.
    ```bash
    make
    ```
3.  **Iniciar la simulación en QEMU**:
    Como en este capítulo el kernel utiliza el disco principal (`device = 0` / Drive 0) para leer el filesystem Ext2, se debe pasar la imagen de disco formateada (`disk.img` o el disquete `floppyA`) como el disco de arranque principal:
    ```bash
    qemu-system-i386 -kernel kern/kernel -drive format=raw,file=disk.img,if=ide
    ```

---
*Documentación generada para el proyecto PEPIN — Sistema Operativo Educativo*
