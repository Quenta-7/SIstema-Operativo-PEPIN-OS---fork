# Proceso de Arranque Paso a Paso - Capítulo XVI (GRUB / Multiboot)

Este documento describe cronológicamente la secuencia de inicio de **PEPIN OS** en el **Capítulo XVI**, desde el momento en que se enciende el ordenador (o máquina virtual) hasta que se ejecutan las primeras tareas de usuario.

---

## Fases del Proceso de Arranque

```mermaid
graph TD
    A[1. BIOS / UEFI] --> B[2. GRUB / Cargador Multiboot]
    B --> C[3. Entrada en Ensamblador: boot.asm]
    C --> D[4. kmain: Inicialización GDT]
    D --> E[5. Inicialización IDT y PIC]
    E --> F[6. Carga del Task Register TSS]
    F --> G[7. Activación de Paginación]
    G --> H[8. Carga de Tareas de Usuario]
    H --> I[9. sti y Multitarea Round-Robin]
```

---

### Fase 1: BIOS y GRUB (Fase de Pre-arranque)
1. **Encendido y BIOS**: La BIOS realiza el POST (Power-On Self-Test), lee el sector de arranque de la disquetera/disco y cede el control a **GRUB**.
2. **Cargador de Arranque (GRUB)**: 
   * GRUB lee el archivo de configuración (`menu.lst`) y localiza el archivo ejecutable `/kernel` (formato ELF).
   * GRUB lee la cabecera **Multiboot** definida en `boot.asm` para verificar la firma mágica (`0x1BADB002`).
   * GRUB realiza las siguientes tareas de bajo nivel de forma automática:
     * Activa la línea A20 (acceso a memoria de más de 1MB).
     * Pasa el procesador de Modo Real (16 bits) a **Modo Protegido (32 bits)**.
     * Deshabilita las interrupciones hardware (`cli`).
     * Rellena la estructura `multiboot_info` en memoria (con información de la RAM real, etc.).
     * Almacena el puntero de esta estructura en el registro `EBX` y el número mágico en `EAX`.
     * Salta a la dirección del punto de entrada del binario ELF (`_start`).

---

### Fase 2: Entrada en Ensamblador (`boot.asm`)
1. El control del procesador entra en `_start` y de inmediato salta a `start:`.
2. **Paso de parámetros**:
   ```nasm
   push ebx    ; Apila el puntero a multiboot_info (pasado por GRUB en EBX)
   call kmain  ; Llama a kmain() en kernel.c
   ```
   Esto permite que nuestra función principal en C reciba la estructura `mbi` directamente como argumento.

---

### Fase 3: kmain e Inicialización del Sistema (`kernel.c`)

Una vez en `kmain(struct multiboot_info *mbi)`, el sistema realiza la configuración en el siguiente orden:

#### 1. Configuración de la GDT (`init_gdt()` en `gdt.c`)
* El kernel hereda una GDT temporal de GRUB, pero necesita configurar la suya propia.
* Define 8 descriptores en el array `kgdt`:
  * `0`: Descriptor nulo obligatorio.
  * `1`: Código Kernel (DPL 0, base `0x0`, límite 4 GB).
  * `2`: Datos Kernel (DPL 0, base `0x0`, límite 4 GB).
  * `3`: Pila Kernel (DPL 0, base `0x0`, expand-down).
  * `4`: Código Usuario / Ring 3 (DPL 3, base `0x0`, límite 4 GB).
  * `5`: Datos Usuario / Ring 3 (DPL 3, base `0x0`, límite 4 GB).
  * `6`: Pila Usuario / Ring 3 (DPL 3, base `0x0`, expand-down).
  * `7`: **TSS (Task State Segment)**: Apunta a una estructura `default_tss` en memoria. Almacena la pila de kernel (`esp0 = 0x1FFF0`, `ss0 = 0x18`) para que, cuando ocurra una interrupción en Ring 3, la CPU sepa cambiar instantáneamente a la pila de Ring 0 de forma segura.
* Copia el array a la dirección física `GDTBASE` (`0x0`) y carga el registro GDTR con `lgdtl`.
* Actualiza los selectores de datos (`DS`, `ES`, `FS`, `GS`) a `0x10` (datos kernel).
* Realiza un salto largo (`ljmp $0x08, $next`) para recargar `CS` con `0x08` (código kernel) y vaciar el pipeline de instrucciones.
* Modifica la pila actualizando `SS` a `0x18` (pila kernel) y `ESP` a `0x1FFF0`.

#### 2. Configuración de la IDT (`init_idt()` en `idt.c`)
* Registra los manejadores de interrupción para:
  * Excepciones del procesador (errores de división por cero, fallos de página `#PF`, etc.).
  * La llamada al sistema o **Syscall** (`int $0x30`, registrada como `TRAP GATE` de nivel 3 para que los procesos de usuario puedan invocarla).
  * Las interrupciones hardware (IRQs).
* Carga la dirección de la IDT en el registro de hardware IDTR mediante `lidtl`.

#### 3. Reprogramación del PIC (`init_pic()` en `pic.c`)
* Por defecto en los PCs, las interrupciones hardware del PIC (como el reloj del sistema o el teclado) chocan con las excepciones del procesador.
* Se reprograma el chip controlador de interrupciones (8259 PIC) para desplazar las IRQs de forma que la **IRQ 0** (reloj) apunte a la interrupción **32** (0x20) y la **IRQ 1** (teclado) a la **33** (0x21).

#### 4. Carga del Task Register (TR)
* Se ejecuta `asm("movw $0x38, %ax; ltr %ax")` para cargar el Task Register con el selector `0x38` (TSS). A partir de este momento, la CPU está lista para cambiar de Ring 3 a Ring 0 ante una interrupción.

#### 5. Activación de Paginación (`init_mm()` en `mm.c`)
* Utiliza el campo `mbi->high_mem` proporcionado por GRUB para saber cuánta RAM real tiene el sistema.
* Inicializa un **bitmap** de páginas físicas (marcando como usadas las áreas ocupadas por la BIOS, la tarjeta de video VGA y el propio kernel).
* Crea el directorio de páginas (`Page Directory`) del kernel en el que mapea los primeros megabytes de memoria (mapeo de identidad: virtual = física).
* Escribe la dirección del Page Directory en el registro de control `CR3`.
* Activa la paginación encendiendo el bit 31 del registro `CR0`.

#### 6. Carga de Procesos de Usuario (`load_task()` en `process.c`)
* El kernel copia los binarios/funciones de las tareas a direcciones físicas libres:
  * `task1` es copiada a `0x200000` (2 MB).
  * `task2` es copiada a `0x300000` (3 MB).
* Para cada proceso:
  * Se reserva un directorio de páginas individual.
  * Se mapea la memoria del proceso (su código se asocia a la dirección virtual de usuario `0x40000000`).
  * Se crea una pila de usuario y una **pila de kernel propia** asignando una página física nueva para evitar colisiones.
  * Se guardan los valores iniciales de los registros del procesador en su estructura de proceso (`p_list[]`), listos para simular que ya estaba ejecutándose.

---

### Fase 4: Lanzamiento de la Multitarea
1. Se oculta el cursor en pantalla (`hide_cursor()`).
2. Se ejecuta la instrucción `sti` para **habilitar las interrupciones** a nivel de hardware.
3. El kernel entra en un bucle infinito `while(1);` en Ring 0.
4. Casi inmediatamente, el temporizador del hardware envía la primera interrupción **IRQ 0** (reloj).
5. La CPU interrumpe el bucle `while(1);` y ejecuta el manejador de interrupción del reloj.
6. El planificador (`schedule()` en `schedule.c`) decide que es hora de ejecutar el primer proceso (`task1`).
7. El planificador carga el `CR3` del proceso y realiza un `iret` (interrupt return). Al retornar con los registros cargados de la estructura, la CPU cambia el privilegio a **Ring 3** y salta a la dirección virtual `0x40000000`.
8. ¡El sistema operativo ya está en marcha y conmutará entre `task1` y `task2` periódicamente con cada tick de reloj!
