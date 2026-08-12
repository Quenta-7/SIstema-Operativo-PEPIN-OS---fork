# Documentación: Capítulo XVIII del Proyecto PEPIN

> **Proyecto:** PEPIN — Pequeño Sistema Operativo Educativo  
> **Fecha:** 2026-07-24  
> **Alcance:** Capítulo XVIII — Controlador de Disco ATA/IDE en Modo PIO (Lectura y Escritura de Sectores)

---

## 1. Introducción y Arquitectura del Capítulo XVIII

El **Capítulo XVIII** de PEPIN OS aborda un paso crítico en la evolución del núcleo: el establecimiento de la **comunicación persistente con el almacenamiento secundario**. En los capítulos anteriores (como el XVII), el sistema operativo gestionaba memoria virtual y multitarea en RAM, pero carecía de mecanismos para leer o escribir datos directamente en dispositivos de almacenamiento físico o virtualizados.

En este capítulo se implementa un **controlador de disco ATA/IDE** básico operando en **Modo PIO (Programmed Input/Output)**. Esto permite al kernel interactuar directamente con los puertos E/S del controlador del bus primario IDE para leer y escribir sectores individuales de 512 bytes en discos duros o disquetes sin requerir controladores de interrupciones o DMA complejos.

### Objetivos del Capítulo
- **Controlador IDE en Modo PIO**: Implementar las funciones de bajo nivel `bl_read()` y `bl_write()` para leer y escribir sectores de 512 bytes en el disco.
- **Acceso a Puertos de 16 bits**: Ampliar la interfaz de E/S (`io.h`) con instrucciones de ensamblador inline `inw` y `outw` para la transferencia de palabras de 16 bits.
- **Protocolo y Handshake ATA**: Aplicar las temporizaciones (delays de 400ns) y sondeos de estado (*polling*) de los registros de control (flags `BSY` y `DRQ`).
- **Prueba Dinámica de E/S**: Demostrar el funcionamiento de lectura y escritura en el sector LBA 2 utilizando búferes dinámicos asignados por `kmalloc()`.

---

## 2. Principios de Operación del Controlador IDE/ATA (Modo PIO)

El modo **PIO (Programmed I/O)** exige que la CPU transfiera activamente cada palabra de datos entre los registros del procesador y los puertos I/O del controlador de disco.

### Registros del Controlador IDE Primario (Bus 0x1F0 - 0x1F7)

El controlador IDE primario responde a un conjunto de direcciones de puertos I/O en la arquitectura x86:

| Puerto | Dirección / Nombre | Función al Escribir | Función al Leer |
|--------|---------------------|----------------------|------------------|
| `0x1F0` | Data Register | Registro de datos (16 bits) | Registro de datos (16 bits) |
| `0x1F1` | Features / Error | Características | Registro de Errores |
| `0x1F2` | Sector Count | Cantidad de sectores a transferir | Sectores restantes |
| `0x1F3` | LBA Low | Bits 0 a 7 de la dirección LBA | Bits 0 a 7 de la dirección LBA |
| `0x1F4` | LBA Mid | Bits 8 a 15 de la dirección LBA | Bits 8 a 15 de la dirección LBA |
| `0x1F5` | LBA High | Bits 16 a 23 de la dirección LBA | Bits 16 a 23 de la dirección LBA |
| `0x1F6` | Drive / Head | Selección de unidad, modo LBA y bits LBA 24-27 | Información de unidad elegida |
| `0x1F7` | Command / Status | Envío de comandos (`0x20` lectura, `0x30` escritura) | Registro de Estado (Status Flags) |

### Flags del Registro de Estado (`0x1F7`)
- **`BSY` (Bit 7 - Busy)**: Indica que la unidad está ocupada procesando un comando o restableciéndose. Ningún otro registro debe ser escrito mientras este bit esté activo.
- **`DRQ` (Bit 3 - Data Request)**: Indica que la unidad ha preparado los datos del sector y está lista para transferirlos a la RAM (en lectura), o que está lista para recibir datos (en escritura).

---

## 3. Análisis de Código del Subsistema de Disco

### 3.1 Instrucciones de E/S de 16 bits: [io.h](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XVIII/kern/io.h)

El bus IDE transfiere datos en palabras (*words*) de 16 bits. Para respaldar esta transferencia, se agregan las macros `outw` e `inw`:

```c
/* escribe un mot de 16 bits sur un port */
#define outw(port,value) \
	asm volatile ("outw %%ax, %%dx" :: "d" (port), "a" (value));

/* lit un mot de 16 bits sur un port */
#define inw(port) ({		\
	u16 _v;			\
	asm volatile ("inw %%dx, %%ax" : "=a" (_v) : "d" (port));	\
        _v;			\
})
```

---

### 3.2 Implementación del Controlador: [disk.c](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XVIII/kern/disk.c)

#### 1. Configuración Común de Parámetros ATA: `bl_common()`
Prepara los registros I/O con la dirección LBA del bloque deseado y la cantidad de sectores a transferir:

```c
int bl_common(int drive, int numblock, int count)
{
	/* Espera a que el disco borre el flag BSY (Busy) */
	while (inb(0x1F7) & 0x80);

	/* Selecciona la unidad (Drive 0 o 1), activa modo LBA (0xE0) y bits 24-27 de LBA */
	outb(0x1F6, 0xE0 | (drive << 4) | ((numblock >> 24) & 0x0F));

	/* Retardo de 400ns requerido por el estándar ATA (4 lecturas al registro de estado) */
	inb(0x1F7);
	inb(0x1F7);
	inb(0x1F7);
	inb(0x1F7);

	outb(0x1F1, 0x00);                             /* Byte nulo */
	outb(0x1F2, count);                             /* Cantidad de sectores */
	outb(0x1F3, (unsigned char) numblock);          /* LBA bits 0-7 */
	outb(0x1F4, (unsigned char) (numblock >> 8));   /* LBA bits 8-15 */
	outb(0x1F5, (unsigned char) (numblock >> 16));  /* LBA bits 16-23 */

	return 0;
}
```

#### 2. Lectura de Sectores: `bl_read()`
Envía el comando `0x20` (Read Sectors), espera que `DRQ` esté activo y lee 256 palabras (512 bytes) por sector:

```c
int bl_read(int drive, int numblock, int count, char *buf)
{
	u16 tmpword;
	int idx;

	bl_common(drive, numblock, count);
	outb(0x1F7, 0x20); /* Comando de Lectura ATA */

	/* Espera que BSY se apague y DRQ (bit 3) se active (mascara 0x88 == 0x08) */
	while ((inb(0x1F7) & 0x88) != 0x08);

	/* Lectura de 256 palabras de 16 bits por cada sector solicitado */
	for (idx = 0; idx < 256 * count; idx++) {
		tmpword = inw(0x1F0);
		buf[idx * 2] = (unsigned char) tmpword;
		buf[idx * 2 + 1] = (unsigned char) (tmpword >> 8);
	}

	return count;
}
```

#### 3. Escritura de Sectores: `bl_write()`
Envía el comando `0x30` (Write Sectors), espera que `DRQ` esté activo y escribe 256 palabras por sector al puerto `0x1F0`:

```c
int bl_write(int drive, int numblock, int count, char *buf)
{
	u16 tmpword;
	int idx;

	bl_common(drive, numblock, count);
	outb(0x1F7, 0x30); /* Comando de Escritura ATA */

	/* Espera que BSY se apague y DRQ (bit 3) se active */
	while ((inb(0x1F7) & 0x88) != 0x08);

	/* Escritura de 256 palabras de 16 bits por sector */
	for (idx = 0; idx < 256 * count; idx++) {
		tmpword = (buf[idx * 2 + 1] << 8) | buf[idx * 2];
		outw(0x1F0, tmpword);
	}

	return count;
}
```

---

### 3.3 Prueba Dinámica en el Núcleo: [kernel.c](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XVIII/kern/kernel.c)

En la función `kmain`, tras inicializar la paginación y el heap del kernel (`kmalloc`), se realiza un test de persistencia sobre el **sector LBA 2** del disco 0:

```c
{
	/* Test de escritura */
	char *msg = "Hello world\n";
	char *buf;
	int i;

	buf = (char *) kmalloc(512);
	for (i = 0; i < 512; i++)
		buf[i] = 0;
	memcpy((char *) buf, (char *) msg, strlen(msg) + 1);
	printk("Test d'ecriture sur disque\n");
	bl_write(0, 2, 1, buf);

	/* Test de lectura */
	for (i = 0; i < 512; i++)
		buf[i] = 0;
	bl_read(0, 2, 1, buf);
	printk("Test de lecture sur disque\n");
	printk("buf: %s\n", buf);

	printk("System halted\n");
	asm("hlt");
}
```

---

## 4. Flujo de E/S de Disco en Modo PIO

La interacción entre el procesador y el controlador de disco sigue el ciclo de handshake y polling de registros:

```mermaid
sequenceDiagram
    autonumber
    participant Kernel as PEPIN Kernel
    participant Ports as Registros I/O (0x1F0 - 0x1F7)
    participant Disk as Unidad IDE (Drive 0)

    Kernel->>Ports: inb(0x1F7) [Sondeo de BSY]
    Ports-->>Kernel: BSY == 0 (Unidad Lista)
    Kernel->>Ports: outb(0x1F6) [Selecciona Drive 0 + Modo LBA]
    Kernel->>Ports: 4x inb(0x1F7) [Retardo 400ns]
    Kernel->>Ports: outb(0x1F2..0x1F5) [LBA y Count]
    
    alt Lectura (bl_read)
        Kernel->>Ports: outb(0x1F7, 0x20) [Comando READ]
        Disk-->>Ports: Prepara sector en búfer interno & activa DRQ
        Kernel->>Ports: inb(0x1F7) [Sondeo de DRQ]
        Ports-->>Kernel: DRQ == 1 (Datos Listos)
        loop 256 palabras (512 bytes)
            Kernel->>Ports: inw(0x1F0) [Lee palabra 16-bit]
            Ports-->>Kernel: Retorna tmpword -> buf
        end
    else Escritura (bl_write)
        Kernel->>Ports: outb(0x1F7, 0x30) [Comando WRITE]
        Kernel->>Ports: inb(0x1F7) [Sondeo de DRQ]
        Ports-->>Kernel: DRQ == 1 (Listo para escribir)
        loop 256 palabras (512 bytes)
            Kernel->>Ports: outw(0x1F0, tmpword) [Escribe palabra 16-bit]
        end
        Disk-->>Ports: Vuelca datos al medio físico
    end
```

---

## 5. Diferencias entre el Capítulo XVII, XVIII y XIX

| Característica | Capítulo XVII | Capítulo XVIII | Capítulo XIX |
|----------------|----------------|----------------|--------------|
| **Alcance Principal** | Gestión de Memoria Virtual (Paginación) | **Controlador de Disco en Crudo (PIO)** | **Sistema de Archivos Ext2** |
| **Acceso a Almacenamiento** | Inexistente (operación puramente en RAM) | **Acceso a sectores físicos de 512 bytes** (`bl_read`, `bl_write`) | Lectura por desplazamientos de byte no alineados (`disk_read`) |
| **Abstracción de Datos** | N/A | Bloques LBA en bruto (sin estructura de archivos) | Archivos, Directorios, Inodes y Superbloques Ext2 |
| **Instrucciones I/O** | `inb` / `outb` (8 bits) | **`inw` / `outw` (16 bits)** para bus de datos IDE | Hereda `inw` / `outw` a través de `disk.c` |
| **Prueba en `kmain`** | Multitarea de `task1` y `task2` con paginación | Escribe `"Hello world\n"` en sector 2, lo lee e imprime | Lee e imprime el contenido del **Inode 14** desde una imagen Ext2 |

---

## 6. Instrucciones para la Compilación y Simulación

### 6.1 Compilación del Kernel
Para compilar el núcleo del Capítulo XVIII:

```bash
# Navegar al directorio del Capitulo XVIII
cd "/home/quentasi/Escritorio/PEPIN/CAPITULO XVIII"

# Limpiar binarios y objetos anteriores
make clean -C kern/

# Compilar el kernel (genera kern/kernel)
make -C kern/
```

### 6.2 Creación de una Imagen de Disco de Prueba
Como se describe en [00README](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XVIII/00README), se puede generar una imagen vacía de 10 MB (`disk.img`) o de disquete (`floppyA`):

```bash
# Generar una imagen de disquete de 1.44 MB llena de ceros
dd if=/dev/zero of=floppyA bs=1024 count=1440

# Formatear la imagen (opcional)
mkfs.ext2 floppyA
```

### 6.3 Simulación en QEMU
Para ejecutar el núcleo en QEMU pasando una imagen de disco cruda como dispositivo IDE:

```bash
# Opción 1: Iniciar QEMU con el kernel Multiboot y la imagen de disco IDE adjunta
qemu-system-i386 -kernel kern/kernel -drive format=raw,file=disk.img,if=ide

# Opción 2: Usar la imagen de disquete floppyA
qemu-system-i386 -kernel kern/kernel -drive format=raw,file=floppyA,if=ide
```

---
*Documentación generada para el proyecto PEPIN — Sistema Operativo Educativo*
