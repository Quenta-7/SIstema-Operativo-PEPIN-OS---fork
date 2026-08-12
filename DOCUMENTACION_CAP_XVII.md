# Documentación: Capítulo XVII del Proyecto PEPIN

> **Proyecto:** PEPIN — Pequeño Sistema Operativo Educativo  
> **Fecha:** 2026-07-17  
> **Alcance:** Capítulo XVII — Gestión de Memoria Física (Bitmap) y Virtual (Paginación) bajo GRUB/Multiboot

---

## 1. Introducción y Arquitectura del Capítulo XVII

El **Capítulo XVII** representa el hito de madurez en la gestión de memoria de PEPIN OS. En capítulos previos se utilizaba un mapa de paginación estático o limitado. En este capítulo, el kernel se conecta directamente con la estructura de información de **Multiboot/GRUB** para leer la RAM real del sistema de forma dinámica y activar un **sistema de paginación en dos niveles con aislamiento completo de procesos**.

### Objetivos del Capítulo
- **Asignación Física Dinámica**: Implementar un asignador de páginas físicas de 4 KB gobernado por un mapa de bits (`mem_bitmap`).
- **Aislamiento en Ring 3**: Crear directorios de páginas independientes para cada proceso de usuario.
- **Mapeo de Identidad y de Usuario**: Mapear de forma idéntica los primeros 4 MB (Kernel) y situar las tareas de usuario a partir del desplazamiento virtual `0x40000000` (`USER_OFFSET`).

---

## 2. Mapa y Estructura de Memoria Virtual

La traducción de memoria virtual a física en PEPIN sigue el estándar de paginación de dos niveles de Intel 80386:

```text
  Dirección Virtual (32 bits)
  +-------------------------+-------------------------+-------------------------+
  |  Directorio de Páginas  |    Tabla de Páginas     | Desplazamiento (Offset) |
  |   (PDI) [Bits 31 - 22]  |   (PTI) [Bits 21 - 12]  |    [Bits 11 - 0]        |
  +-------------------------+-------------------------+-------------------------+
             |                           |                           |
             | (10 bits)                 | (10 bits)                 | (12 bits)
             v                           v                           v
      Page Directory                Page Table                  Página Física
   (1024 entradas * 4B)        (1024 entradas * 4B)             (Marco 4 KB)
```

### Constantes de la MMU (`mm.h`)
- **`PAGESIZE` (4096)**: Tamaño de página estándar (4 KB).
- **`RAM_MAXPAGE` (0x100000)**: Cantidad máxima de páginas físicas direccionables (1,048,576 páginas, equivalente a 4 GB de RAM).
- **`KERNEL_BASE` (0x100000)**: Dirección de inicio del kernel en la memoria física (1 MB).
- **`USER_OFFSET` (0x40000000)**: Desplazamiento virtual de usuario (1 GB). El código y datos del proceso de usuario se traducen a partir de esta dirección virtual, ocultando la dirección física real donde residen.
- **`USER_STACK` (0xE0000000)**: Límite superior virtual para la pila de usuario (3.5 GB).

---

## 3. Análisis de Código del Núcleo de Memoria

El subsistema de memoria se divide en dos componentes: el encabezado descriptivo [mm.h](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XVII/kern/mm.h) y la implementación lógica [mm.c](file:///home/quentasi/Escritorio/PEPIN/CAPITULO%20XVII/kern/mm.c).

### 3.1 Estructuras de Hardware de la MMU
Intel requiere descriptores empaquetados de 32 bits para el directorio y las tablas de páginas:

#### Entrada del Directorio de Páginas (`pd_entry`)
```c
struct pd_entry {
	u32 present:1;          /* 1 = Tabla de páginas presente en RAM física */
	u32 writable:1;         /* 1 = Lectura/Escritura, 0 = Sólo Lectura */
	u32 user:1;             /* 1 = Ring 3 (Usuario), 0 = Ring 0 (Supervisor) */
	u32 pwt:1;              /* Page Write-Through (Caché) */
	u32 pcd:1;              /* Page Cache Disable */
	u32 accessed:1;         /* CPU establece en 1 cuando la página se lee/escribe */
	u32 _unused:1;          /* Bit no utilizado */
	u32 page_size:1;        /* 0 = Páginas de 4 KB, 1 = Páginas de 4 MB */
	u32 global:1;           /* Evita purgar la entrada del caché TLB */
	u32 avail:3;            /* Bits de uso libre para el kernel */
	u32 page_table_base:20; /* 20 bits altos de la dirección física de la Tabla de Páginas */
} __attribute__ ((packed));
```

#### Entrada de la Tabla de Páginas (`pt_entry`)
```c
struct pt_entry {
	u32 present:1;          /* 1 = Marco físico presente en RAM */
	u32 writable:1;         /* 1 = Lectura/Escritura, 0 = Sólo Lectura */
	u32 user:1;             /* 1 = Ring 3 (Usuario), 0 = Ring 0 (Supervisor) */
	u32 pwt:1;              /* Page Write-Through */
	u32 pcd:1;              /* Page Cache Disable */
	u32 accessed:1;         /* CPU establece en 1 al acceder */
	u32 dirty:1;            /* 1 = Se ha escrito en la página física */
	u32 pat:1;              /* Page Attribute Table */
	u32 global:1;           /* Evita purgar de TLB en cambios de CR3 */
	u32 avail:3;            /* Disponibles para el kernel */
	u32 page_base:20;       /* 20 bits altos de la dirección del marco físico en RAM */
} __attribute__ ((packed));
```

---

### 3.2 Lógica del Administrador de Páginas (`mm.c`)

#### 1. Búsqueda y Reserva Física: `get_page_frame()`
Utiliza un bitmap global (`mem_bitmap`) donde cada bit representa una página de 4 KB.
- **Funcionamiento**: Recorre el bitmap buscando un byte que no sea `0xFF` (lo que indica que al menos un bit es `0` / libre). Localiza el bit específico, lo marca como usado (`set_page_frame_used`) y devuelve la dirección física correspondiente (`page * 4096`).

#### 2. Inicialización de Memoria y Paginación: `init_mm(u32 high_mem)`
Realiza las siguientes fases de inicialización en el arranque:
- **Lectura de RAM Real**: Obtiene la cantidad de RAM física reportada por GRUB (parámetro `high_mem` en KB) y calcula el límite de páginas físicas (`pg_limit = (high_mem * 1024) / PAGESIZE`).
- **Reserva Inicial**:
  - Marca como usadas las páginas críticas (Página 0 para la IDT/GDT, la zona del núcleo de 1 MB a 2 MB y la memoria de hardware/VGA de 0xA0000 a 0x100000).
  - Marca como *no disponibles* todas las páginas que superen el límite físico de la RAM del computador.
- **Creación del Espacio de Memoria Base**: Asigna marcos para el Directorio de Páginas principal (`pd0`) y la primera Tabla de Páginas (`pt0`).
- **Mapeo de Identidad**: Rellena `pt0` para mapear los primeros 4 MB de memoria física 1:1 (`vaddr == paddr`) con permisos de Supervisor (`| 3`).
- **Activación por Hardware**: Mediante ensamblador inline, carga la dirección de `pd0` en el registro `CR3` y establece el bit 31 del registro `CR0` (`PAGING_FLAG` = `0x80000000`).

#### 3. Creación de Espacios de Tarea: `pd_create(u32* code_phys_addr, unsigned int code_size)`
Crea el mapa de memoria virtual privado de cada tarea de usuario:
- Asigna un marco físico para el nuevo Directorio de Páginas (`pd`).
- **Mapeo del Kernel**: Copia la entrada 0 del directorio del kernel en la entrada 0 del nuevo directorio (`pd[0] = pd0[0]`). Esto permite que el código del núcleo y sus manejadores sigan mapeados en el espacio virtual del proceso de usuario, evitando recargar `CR3` al procesar interrupciones y syscalls.
- **Mapeo de Usuario**: Calcula las páginas del binario y crea tablas de páginas a partir de `USER_OFFSET` (`0x40000000`), vinculando estas páginas virtuales con las direcciones físicas del código del programa (`code_phys_addr`). Se activan los bits de privilegios de usuario (`| 7`, Ring 3).

---

## 4. Flujo de Ejecución y Planificación

El ciclo de vida del Capítulo XVII funciona bajo la siguiente secuencia en kmain:

```
[Arranque GRUB]
       │  (Pasa struct multiboot_info en EBX)
       ▼
[boot.asm -> kmain()]
       │
       ├─► [init_gdt()]  --> Carga la GDT e inicializa el TSS (Task Register)
       ├─► [init_idt()]  --> Registra stubs e interrupciones (incluyendo #PF e int 0x30)
       ├─► [init_pic()]  --> Mapea los IRQs a los vectores de interrupción de CPU (32+)
       ├─► [init_mm()]   --> Inicializa el bitmap y activa paginación (CR3 = pd0)
       │
       ├─► [load_task()] --> Registra procesos en la p_list (cada uno tiene su pila de kernel y CR3)
       │       │
       │       ├─► Copia código de la tarea a RAM física
       │       ├─► Llama a pd_create() para armar el Directorio de Páginas (CR3)
       │       └─► Asigna página física para la pila del kernel (esp0)
       │
       └─► [Habilitar STI]
               │  (El temporizador IRQ 0 dispara schedule() cada tick)
               ▼
   [Conmutación Contexto (schedule.c)]
       ├─► Guarda los registros del proceso actual
       ├─► Selecciona el siguiente proceso mediante Round-Robin
       ├─► Actualiza TSS (esp0 = kstack.esp0)
       ├─► Carga CR3 con el Directorio de Páginas del nuevo proceso (Cambio de Espacio Virtual)
       └─► IRET --> Conmuta a modo usuario (Ring 3) o retorna a la syscall
```

---

## 5. Diferencias entre el Capítulo XVI y el Capítulo XVII

| Característica | Capítulo XVI | Capítulo XVII |
|----------------|--------------|---------------|
| **Paginación** | Inexistente (direccionamiento físico directo) | Activa (en dos niveles, a través de `CR3` y `CR0`) |
| **Aislamiento**| Nulo (cualquier tarea puede acceder a la memoria de otra) | Completo (procesos aislados con directorios de página propios) |
| **Asignador Físico** | No implementado | Bitmap dinámico (`mem_bitmap` y `get_page_frame()`) |
| **Mapeo de Usuario** | No aplica | Mapeado a partir de la dirección virtual `0x40000000` |
| **Manejo de Excepciones** | Manejo básico | Excepción de Fallo de Página (`#PF` vector 14) activa con CR2 |

---

## 6. Instrucciones para la Compilación y Simulación

### Requisitos previos
Compilador cruzado de 32 bits (o GCC con flag `-m32`), NASM, y QEMU instalados.

### Comandos de Compilación y Limpieza
Para compilar el núcleo e iniciar la simulación en QEMU:

```bash
# Limpiar binarios anteriores
make clean

# Compilar el kernel (genera el ejecutable ELF 'kern/kernel')
make

# Iniciar simulación del kernel Multiboot en QEMU
qemu-system-i386 -kernel kern/kernel
```

---
*Documentación generada para el proyecto PEPIN — Sistema Operativo Educativo*
