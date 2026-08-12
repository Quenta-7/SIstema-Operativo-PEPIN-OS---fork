# Documentación: Capítulos X – XVI del Proyecto PEPIN

> **Proyecto:** PEPIN — Pequeño Sistema Operativo Educativo  
> **Fecha:** 2026-06-16  
> **Alcance:** Capítulos X al XVI — correcciones de compilación y descripción funcional

---

## 1. Correcciones Aplicadas a Todos los Capítulos

Los capítulos del X al XVI fueron escritos originalmente para compiladores y enlazadores más antiguos. Al compilarlos con GCC y LD modernos sobre un sistema de 64 bits, aparecieron tres categorías de errores recurrentes que se corrigieron de forma sistemática.

---

### 1.1 Error: Flags de Compilación Incorrectos

**Archivo afectado:** `kern/Makefile` en todos los capítulos  
**Línea original:**
```makefile
CC=gcc -Wall
```

**Errores producidos (ejemplo del Cap. X):**
```
kernel.c:62: Error: invalida sufijo de instrucción para «pushf»
kernel.c:63: Error: invalida sufijo de instrucción para «pop»
kernel.c:66: Error: no coincide tamaño de operando para «push»
```
El compilador generaba código de 64 bits por defecto. Las instrucciones de ensamblador inline (`pushfl`, `popl`, `push %%eax`, `iret`) son de 32 bits y son incompatibles con el modelo de 64 bits.

**Corrección aplicada:**
```makefile
CC=gcc -m32 -fno-pie -ffreestanding -fno-stack-protector -Wall
```

| Flag | Propósito |
|------|-----------|
| `-m32` | Genera código de 32 bits |
| `-fno-pie` | Desactiva Position Independent Executable (incompatible con kernel bare-metal) |
| `-ffreestanding` | No asume librería estándar de C |
| `-fno-stack-protector` | Desactiva canarios de pila (no hay soporte en bare-metal) |

---

### 1.2 Error: Linker Sin Soporte para ELF 32 bits

**Archivo afectado:** `kern/Makefile` en todos los capítulos  
**Línea original (caps. X–XV):**
```makefile
ld --oformat binary -Ttext 1000 $^ -o $@
```
**Línea original (cap. XVI):**
```makefile
ld -Ttext=100000 --entry=_start $^ -o $@
```

**Error producido:**
```
ld: gdt.o: Relocations in generic ELF (EM: 3)
ld: sched.o: error adding symbols: file in wrong format
```
El enlazador moderno por defecto opera en 64 bits (EM_X86_64) y rechaza los objetos de 32 bits (EM_386).

**Corrección aplicada (caps. X–XV):**
```makefile
ld -m elf_i386 --oformat binary -Ttext 1000 $^ -o $@
```
**Corrección aplicada (cap. XVI):**
```makefile
ld -m elf_i386 -Ttext=100000 --entry=_start $^ -o $@
```

---

### 1.3 Error: Regla de Patrón Incorrecta en Makefile

**Archivo afectado:** `kern/Makefile` en todos los capítulos  
**Línea original:**
```makefile
.o: .c
	$(CC) -c $^
```
Esta regla es sintácticamente incorrecta en GNU Make moderno (no especifica variables de sustitución automática ni el nombre del archivo de salida).

**Error producido:** Los archivos `.c` no se compilaban correctamente; make no encontraba la regla aplicable.

**Corrección aplicada:**
```makefile
%.o: %.c
	$(CC) -c $< -o $@
```

---

### 1.4 Error: Definiciones Múltiples de Variables Globales en Headers

**Archivos afectados:** `kern/gdt.h` e `kern/idt.h` en caps. X al XV

**Error producido:**
```
ld: gdt.o:(.bss+0x0): definiciones múltiples de `default_tss'
ld: idt.o:(.bss+0x0): definiciones múltiples de `kidtr'
ld: idt.o:(.bss+0x20): definiciones múltiples de `kidt'
```
Las variables `default_tss`, `kidtr` y `kidt` estaban **definidas** directamente en los headers. Al incluirse el header desde múltiples `.c`, cada unidad de compilación generaba su propia copia de la variable, y el linker detectaba duplicados.

**Corrección en `gdt.h`** — mover `default_tss` dentro del bloque `#ifdef __GDT__`:
```c
// ANTES (incorrecto):
struct tss default_tss;         // definición suelta en el header

#ifdef __GDT__
    struct gdtdesc kgdt[GDTSIZE];
    struct gdtr kgdtr;
#else
    extern struct gdtdesc kgdt[];
    extern struct gdtr kgdtr;
#endif

// DESPUÉS (correcto):
#ifdef __GDT__
    struct tss default_tss;     // solo se define en gdt.c (que define __GDT__)
    struct gdtdesc kgdt[GDTSIZE];
    struct gdtr kgdtr;
#else
    extern struct tss default_tss;
    extern struct gdtdesc kgdt[];
    extern struct gdtr kgdtr;
#endif
```

**Corrección en `idt.h`** — convertir definiciones a `extern`:
```c
// ANTES (incorrecto):
struct idtr kidtr;
struct idtdesc kidt[IDTSIZE];

// DESPUÉS (correcto):
extern struct idtr kidtr;
extern struct idtdesc kidt[IDTSIZE];
```

**Corrección en `idt.c`** — agregar las definiciones reales:
```c
// Al inicio de idt.c, después de los includes:
struct idtr kidtr;              /* definición real aquí */
struct idtdesc kidt[IDTSIZE];   /* definición real aquí */
```

---

### 1.5 Resumen de Archivos Modificados por Capítulo

| Capítulo | `kern/Makefile` | `kern/gdt.h` | `kern/idt.h` | `kern/idt.c` |
|----------|:-:|:-:|:-:|:-:|
| X  | ✅ | ✅ | ✅ | ✅ |
| XI | ✅ | ✅ | ✅ | ✅ |
| XII| ✅ | ✅ | ✅ | ✅ |
| XIII | ✅ | ✅ | ✅ | ✅ |
| XIV | ✅ | — (ya correcto) | ✅ | ✅ |
| XV | ✅ | — (ya correcto) | ✅ | ✅ |
| XVI | ✅ | — (ya correcto) | ✅ | ✅ |

> El Cap. XIV en adelante ya tenía `gdt.h` correctamente organizado con el patrón `#ifdef __GDT__`.

---

## 2. Descripción Funcional de Cada Capítulo

---

### Capítulo X — Transición al Modo Usuario (Ring 3)

**Archivos nuevos respecto al IX:** Nuevos descriptores en GDT para ring 3, TSS ampliado.

**¿Qué hace?**  
Introduce los **niveles de privilegio** del procesador x86. El kernel corre en ring 0 (privilegio total) y lanza por primera vez una tarea en ring 3 (modo usuario, restringido).

**Secuencia de arranque:**
```
idt loaded → pic configured → gdt loaded → tr loaded
→ Switching to user task (ring3 mode)
→ task1() en ring 3: while(1)
```

**Conceptos clave:**
- GDT ampliada con descriptores de segmento para usuario (ring 3)
- TSS (Task State Segment): guarda `esp0` para el cambio de pila al subir a ring 0
- Salto a ring 3 mediante `iret` con stack preparado manualmente
- Interrupciones de reloj (`.` cada segundo) y teclado funcionan desde ring 3

**Comando de ejecución:**
```bash
cd "CAPITULO X" && qemu-system-i386 -drive format=raw,file=floppyA,if=floppy -boot a
```

---

### Capítulo XI — Llamadas al Sistema (System Calls)

**Archivo nuevo:** `syscalls.c`  
**Modificados:** `int.asm` (agrega `_asm_syscalls`), `idt.c` (vector 0x30 como TRAPGATE)

**¿Qué hace?**  
Implementa el primer mecanismo de **syscall**: el código de usuario puede pedir servicios al kernel de forma controlada y segura mediante la instrucción `int $0x30`.

**Secuencia:**
```
... → Switching to user task (ring3 mode)
→ task1 imprime "task1" vía syscall desde ring 3
```

**Flujo de una syscall:**
```
task1() ring 3:  int $0x30  (eax=1, ebx=puntero_mensaje)
  → CPU sube a ring 0 (TRAPGATE en IDT[0x30])
  → _asm_syscalls: SAVE_REGS, push eax, call do_syscalls
  → do_syscalls(1): lee segmento DS del proceso, calcula dirección real, print()
  → iret → vuelve a ring 3
```

**Conceptos clave:**
- TRAPGATE vs INTGATE: el TRAPGATE permite ser llamado desde ring 3
- El kernel no puede usar directamente punteros del proceso usuario; debe calcular la dirección real sumando la base del segmento DS desde la GDT

**Comando de ejecución:**
```bash
cd "CAPITULO XI" && qemu-system-i386 -drive format=raw,file=floppyA,if=floppy -boot a
```

---

### Capítulo XII — Paginación de Memoria

**Archivo nuevo:** `mm.c`  
**Modificados:** `interrupt.c` (agrega `#PF`), `idt.c` (vector 14 para Page Fault)

**¿Qué hace?**  
Activa el **hardware de paginación** del procesador (bit 31 del registro CR0). Crea un mapa de páginas identidad (virtual = física) para los primeros 4 MB.

**Secuencia:**
```
gdt loaded → idt loaded → pic configured → tr loaded
→ kernel : paging enable   (en azul)
→ kernel : interrupts enable
→ (reloj tick . . .)
```

**Funcionamiento de `init_mm()`:**
```
CR3 → Page Directory (PD0) en 0x20000
  PD0[0] → Page Table (PT0) en 0x21000
    PT0[0..1023] → páginas 0x0000..0x3FF000 (4 MB, identidad)

Activa paginación: CR0 bit 31 = 1
```

**Nuevo manejador `#PF`:** Si se accede a dirección no mapeada, muestra la dirección faltante y el EIP del fallo, luego detiene el sistema.

**Comando de ejecución:**
```bash
cd "CAPITULO XII" && qemu-system-i386 -drive format=raw,file=floppyA,if=floppy -boot a
```

---

### Capítulo XIII — Gestor de Memoria con Bitmap

**Archivos nuevos:** `mm.h`, `printk.c`  
**Expandido:** `mm.c` (bitmap + `get_page_frame()` + `pd_create_task1()`)

**¿Qué hace?**  
Reemplaza la paginación estática del XII por un **gestor de memoria dinámico** con un bitmap de páginas físicas y la capacidad de crear espacios de dirección independientes por proceso.

**Bitmap de páginas:**
```c
u8 mem_bitmap[RAM_MAXPAGE / 8];  // 1 bit por página de 4 KB → gestiona 1 GB
```
- `0` = página libre, `1` = página usada
- Reservas automáticas al arrancar: kernel (0x0→0x20000) y hardware VGA/BIOS (0xA0000→0x100000)
- `get_page_frame()`: busca la primera página libre en el bitmap y la marca como usada

**Espacio de dirección por tarea (`pd_create_task1()`):**
```
Espacio kernel  (0x00000000) → comparte pd0[0] del kernel
Espacio usuario (0x40000000) → nueva page table con código de la tarea
```

**Conceptos clave:** Primera implementación de **aislamiento de memoria** real. Si el proceso accede fuera de 0x40000000, el hardware lanza `#PF` automáticamente.

**Comando de ejecución:**
```bash
cd "CAPITULO XIII" && qemu-system-i386 -drive format=raw,file=floppyA,if=floppy -boot a
```

---

### Capítulo XIV — Planificador de Procesos Round-Robin

**Archivos nuevos:** `process.h`, `process.c`, `schedule.c`, `sched.asm`  
**Modificado:** `kernel.c` (carga y lanza 2 tareas: `task1` y `task2`)

**¿Qué hace?**  
Implementa **multitarea real** con un planificador round-robin que alterna entre dos procesos de usuario activado por el timer (IRQ 0).

**Estructura de proceso:**
```c
struct process {
    unsigned int pid;
    struct { u32 eax,ecx,edx,ebx, esp,ebp,esi,edi,
             eip, eflags, cs,ss,ds,es,fs,gs, cr3; } regs;
};
struct process p_list[32];
struct process *current = 0;
```

**Flujo del planificador:**
```
IRQ 0 → schedule()
  ├─ Guarda registros del proceso actual en p_list[n].regs
  ├─ Elige siguiente: roundrobin (pid+1, o vuelve a 0)
  ├─ Prepara stack para iret con registros del siguiente
  └─ do_switch() en ASM: restaura CR3 (espacio de memoria) + iret
```

**Lo que se ve en QEMU:**
```
kernel : scheduler enable
task1
task2
task1
task2
...
```

**Comando de ejecución:**
```bash
cd "CAPITULO XIV" && qemu-system-i386 -drive format=raw,file=floppyA,if=floppy -boot a
```

---

### Capítulo XV — Pilas de Kernel por Proceso

**Modificados:** `process.h` (agrega `kstack`), `process.c` (asigna página para pila kernel), `schedule.c` (agrega `switch_to_task()` con KERNELMODE/USERMODE)

**¿Qué hace?**  
Resuelve una falla crítica del XIV: todos los procesos compartían la misma pila de kernel. Ahora **cada proceso tiene su propia pila de kernel**, haciendo el planificador seguro ante interrupciones durante syscalls.

**Nuevo campo en `struct process`:**
```c
struct {
    u32  esp0;   // tope de la pila kernel de este proceso
    u16  ss0;    // segmento de pila kernel
} kstack;
```

**Nueva función `switch_to_task(n, mode)`:**
- Actualiza el TSS con la pila kernel del proceso entrante
- Distingue si la conmutación es desde ring 3 (USERMODE) o desde ring 0/syscall (KERNELMODE)
- Detecta si una interrupción llegó durante una syscall (CS == 0x08) y ajusta el ESP correctamente

**Analogía con Linux:** Equivalente a los 8 KB de pila de kernel por `task_struct` en Linux.

**Comando de ejecución:**
```bash
cd "CAPITULO XV" && qemu-system-i386 -drive format=raw,file=floppyA,if=floppy -boot a
```

---

### Capítulo XVI — GRUB/Multiboot: Arranque Estándar

**Archivos nuevos:** `boot.asm` (cabecera Multiboot), `boot.h` (struct multiboot_info)  
**Sin directorio `boot/`:** No hay bootsect propio; GRUB reemplaza todo el bootloader  
**Formato de salida:** ELF (no binario plano)

**¿Qué hace?**  
Abandona el bootloader casero de todos los capítulos anteriores y adopta el **estándar Multiboot/GRUB**, exactamente como lo hacen los sistemas operativos reales. El kernel recibe información del hardware directamente de GRUB.

**Cabecera Multiboot en `boot.asm`:**
```nasm
MULTIBOOT_HEADER_MAGIC = 0x1BADB002   ; firma que GRUB reconoce
MULTIBOOT_HEADER_FLAGS = 0x00000003   ; pide info de memoria
CHECKSUM = -(MAGIC + FLAGS)           ; verificación

multiboot_header:
    dd MULTIBOOT_HEADER_MAGIC
    dd MULTIBOOT_HEADER_FLAGS
    dd CHECKSUM

start:
    push ebx        ; EBX = puntero a multiboot_info (pasado por GRUB)
    call kmain
```

**Detección de RAM real:**
```c
void kmain(struct multiboot_info *mbi)
{
    printk("RAM: %uk lower, %uk upper\n",
           mbi->low_mem,    // ej: 640 KB
           mbi->high_mem);  // ej: 130048 KB = ~127 MB
    init_mm(mbi->high_mem); // usa RAM real detectada por GRUB/BIOS
}
```

**Salida en QEMU:**
```
Pepin is booting...
RAM detected : 640k (lower), 130048k (upper)
Loading GDT                                         OK
Loading IDT                                         OK
Configure PIC                                       OK
Loading Task Register                               OK
Enabling paging                                     OK
Interrupts are enable. System is ready !

task1
task2
task1
...
```

**Diferencias clave respecto a caps. anteriores:**

| Aspecto | Caps. X–XV | Cap. XVI |
|---------|-----------|----------|
| Bootloader | `bootsect.asm` propio | GRUB estándar |
| Formato binario | Raw (`--oformat binary`) | **ELF** |
| Detección RAM | Hardcodeada | **GRUB → `mbi->high_mem`** |
| Arranque QEMU | `-fda floppyA -boot a` | **`-kernel kern/kernel`** |

**Comando de ejecución:**
```bash
cd "CAPITULO XVI" && qemu-system-i386 -kernel kern/kernel
```

---

## 3. Progresión Completa del Proyecto (Caps. X–XVI)

```
Cap. X   → Ring 3: primer proceso de usuario, TSS, iret a ring 3
Cap. XI  → Syscalls: int 0x30, TRAPGATE, comunicación ring3→ring0
Cap. XII → Paginación ON: Page Directory + Page Table, CR0 bit 31
Cap. XIII→ Bitmap de páginas, asignación dinámica, espacios por proceso
Cap. XIV → Scheduler round-robin, multitarea real, cambio de CR3
Cap. XV  → Pila de kernel por proceso, switch_to_task(), robusto ante syscalls
Cap. XVI → GRUB/Multiboot, ELF, detección RAM real → OS completo y estándar
```

---

*Documentación generada para el proyecto PEPIN — Sistema Operativo Educativo*
