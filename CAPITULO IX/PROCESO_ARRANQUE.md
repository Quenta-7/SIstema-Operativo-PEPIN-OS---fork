# Proceso de Arranque - Capítulo IX

Este documento detalla el flujo de ejecución desde que el BIOS cede el control al cargador de arranque (**bootloader**) hasta que el kernel en C toma el mando en modo protegido.

## 1. El Sector de Arranque (bootsect.asm)

El BIOS carga los primeros 512 bytes del disco (sector 1) en la dirección física `0x7C00` y salta a ella. En nuestro proyecto, esto corresponde al código en `bootsect.asm`.

### Inicialización en Modo Real (16 bits)
1. **Configuración de Segmentos**: Se establecen `DS` y `ES` a `0x07C0` para trabajar con direccionamiento relativo al inicio del cargador.
2. **Pila (Stack)**: Se configura una pila temporal en `0x8000:0xF000`.
3. **Carga del Kernel**: 
   - Se utiliza la interrupción de BIOS `int 0x13` (ah=2) para leer los sectores del disco.
   - Se cargan **30 sectores** (definido por `KSIZE`) empezando desde el sector 2.
   - El destino en memoria es la dirección lineal `0x1000` (segmento `BASE = 0x100`).

### Transición a Modo Protegido (32 bits)
1. **GDT (Global Descriptor Table)**: 
   - Se definen descriptores para el segmento de Código (`gdt_cs`) y Datos (`gdt_ds`).
   - El código se encuentra en `GDT.INC`.
2. **Activación del Modo Protegido**:
   - Se desactivan las interrupciones (`cli`).
   - Se carga el puntero de la GDT (`lgdt [gdtptr]`).
   - Se activa el bit de protección (**PE**) en el registro `CR0`.
3. **Salto Largo (Far Jump)**: 
   - Se realiza un `jmp dword 0x8:0x1000`. 
   - `0x8` selecciona el primer descriptor de la GDT (Código).
   - `0x1000` es la dirección donde cargamos el kernel.

---

## 2. Entrada al Kernel (_start en kernel.c)

Una vez en modo protegido de 32 bits, el procesador comienza a ejecutar el código binario generado desde `kernel.c`.

| Paso | Acción | Descripción |
| :--- | :--- | :--- |
| **1** | `init_idt()` | Configura la Tabla de Descriptores de Interrupciones para manejar el teclado y excepciones. |
| **2** | `init_pic()` | Reprograma el Controlador de Interrupciones Programable (PIC) para evitar conflictos con excepciones de la CPU. |
| **3** | `init_gdt()` | El kernel redefine su propia GDT para tener un control total sobre los segmentos de memoria. |
| **4** | **Nueva Pila** | Se establece una pila definitiva en `0x20000` usando ensamblador en línea. |
| **5** | `main()` | Se llama a la función principal que habilita las interrupciones (`sti`) y entra en un bucle infinito esperando entradas del teclado. |

---

## 3. Mapa de Memoria en el Arranque

| Dirección | Contenido |
| :--- | :--- |
| `0x7C00` | Código del cargador de arranque (`bootsect.bin`). |
| `0x1000` | Punto de entrada del Kernel (`_start`). |
| `0x20000` | Ubicación de la pila del Kernel (Stack). |
| `0x9F000` | Pila temporal usada durante la transición en el arrancador. |

---

> [!TIP]
> El paso de modo real a modo protegido es crítico. Una vez en modo protegido, ya no podemos usar las interrupciones del BIOS (`int 0x10`, `int 0x13`, etc.) y debemos interactuar directamente con el hardware mediante puertos de E/S.
