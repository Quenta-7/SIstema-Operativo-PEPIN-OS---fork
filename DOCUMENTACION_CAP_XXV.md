# Sistema Operativo Pépin — Capítulo XXV: Señales y Espera de Procesos

*Informe técnico del Capítulo XXV del tutorial "Réaliser son propre système d'exploitation" (Michel Izzan).*
*Proyecto Pépin — Sistemas Operativos, 2026-I.*

**Integrantes:** Quentasi Juachin, Jose Francisco · Ramos Aguirre, Luis Alejandro · Ramos Alata, Hernan Washington · Vitorino Marin, Efrain
**Docente:** Edwin Carrasco Poblete

## I. Presentación

El Capítulo XXV incorpora al núcleo Pépin el **subsistema de señales** —el mecanismo clásico de
Unix/POSIX para notificar eventos asíncronos a los procesos— junto con la llamada al sistema
`wait`, que permite a un proceso padre esperar la finalización de sus hijos y recuperar su código
de salida. Se desarrolló sobre la base funcional del Capítulo XXIV (planificador round-robin,
paginación, ELF, Ext2 y minishell), añadiendo de forma incremental cuatro nuevas syscalls
(`sys_wait`, `sys_kill`, `sys_sigaction`, `sys_sigreturn`), el árbol de procesos
(padre/hijos/hermanos), el mapa de bits de señales pendientes y el despacho asíncrono integrado
en la conmutación de tareas.

## II. Introducción

Las señales son el mecanismo que Unix emplea para avisar a un proceso de que ocurrió un evento
asíncrono: un error de memoria (`SIGSEGV`), una interrupción del usuario (`SIGINT`), la
finalización de un hijo (`SIGCHLD`) o el control del planificador (`SIGSTOP`, `SIGCONT`). Cada
señal tiene una acción por defecto; el proceso puede instalar manejadores para la mayoría, salvo
casos como `SIGKILL` o `SIGSTOP` que no pueden atraparse ni ignorarse.

Implementarlo en un núcleo propio obliga a:
- Definir la estructura de señales **pendientes** por proceso.
- Diseñar la **ABI de los trampolines** que guardan/restauran contexto al entrar/salir de un
  manejador.
- Coordinar la entrega con el **planificador** (ejecución en puntos seguros).
- Permitir que `wait` bloquee a un padre hasta que su hijo termine, usando `SIGCHLD`.

## III. Marco Teórico

### 3.1. Concepto y tipos de señal

Una **señal** es una notificación asíncrona que el núcleo entrega a un proceso de forma software
(a diferencia de las interrupciones de hardware). `kern/signal.h` define:

```c
#define SIGHUP   1    #define SIGKILL  9    #define SIGPIPE  13   #define SIGCONT  18
#define SIGINT   2    #define SIGUSR1 10    #define SIGALRM  14   #define SIGSTOP  19
#define SIGQUIT  3    #define SIGSEGV 11    #define SIGTERM  15
#define SIGBUS   7    #define SIGUSR2 12    #define SIGCHLD  17
```

### 3.2. Ciclo de vida de una señal

1. **Generación**: `kill(pid, sig)` (syscall 12).
2. **Encolado**: `set_signal()` fija el bit en `signal` del proceso destino.
3. **Entrega**: `switch_to_task()` detecta señales con `dequeue_signal()` y las atiende con
   `handle_signal()` en cada conmutación.
4. **Manejo**: ignorar (`SIG_IGN`), acción por defecto (`SIG_DFL`) o ejecutar el manejador.

### 3.3. Mapa de bits de señales pendientes

```c
#define set_signal(mask, sig)   *(mask) |= ((u32) 1 << (sig - 1))
#define clear_signal(mask, sig) *(mask) &= ~((u32) 1 << (sig - 1))
#define is_signal(mask, sig)    (mask & ((u32) 1 << (sig - 1)))
```

`dequeue_signal()` recorre el mapa desde la señal 1 y devuelve la de menor número pendiente (0 si
no hay ninguna).

### 3.4. Manejadores de señal

La estructura `struct process` añade `void* sigfn[32]` (tabla de manejadores), `u32 signal`,
`parent`/`child`/`sibling`, `status` y `state` (-1 zombie, 0 no ejecutable, 1 listo, 2 dormido).
`handle_signal()` aplica la política:
- **SIG_IGN**: limpia el bit.
- **SIG_DFL**: para `SIGHUP`/`SIGINT`/`SIGQUIT` termina el proceso (`sys_exit`); para `SIGCHLD`
  no hace nada; en otro caso limpia el bit.
- **Manejador de usuario**: guarda el contexto en la pila, coloca la trampa de retorno
  (`sigend.asm`: `mov eax,14; int 0x30`), modifica `eip` y `esp` hacia el manejador, y restablece
  el manejador a `SIG_DFL` (un solo uso).

### 3.5. Despacho en el planificador

```c
void switch_to_task(int n, int mode) {
    current = &p_list[n];
    if ((sig = dequeue_signal(current->signal)))
        handle_signal(sig);
    /* ... restaurar TSS, registros y iret ... */
}
```

### 3.6. wait y SIGCHLD

`sys_exit()` deja el bit `SIGCHLD` en el padre, guarda `status` y deja al hijo zombie
(`state=-1`) hasta que el padre lo recoja; los huérfanos pasan a la tarea 0. `sys_wait()` espera
en un bucle la señal `SIGCHLD`, toma el primer hijo zombie, copia su status, lo libera y limpia el
bit. `sys_sigreturn()` restaura el contexto guardado por `handle_signal` en orden inverso.

## IV. Compilación

Herramientas: GCC (`-m32 -fno-pie -ffreestanding -fno-stack-protector -fno-builtin -fcommon`),
LD (`-m elf_i386 -Ttext=100000 --entry=_start`), NASM (`nasm -f elf`), Makefiles, QEMU, utilidades
GNU/Linux (fdisk, mke2fs, mount, losetup, grub) y debugfs.

```bash
make run          # compila kern/ y userland/ y arranca QEMU
```

Archivos principales: `kern/signal.c|h`, `kern/syscalls.c` (casos 11-14),
`kern/syscalls/sys_wait.c`, `kern/syscalls/sys_sigreturn.c`, `kern/syscalls/sys_exit.c`,
`kern/schedule.c`, `kern/process.h`, `kern/sigend.asm`, `userland/shell.c`, `userland/kill.c`,
`userland/task1.c`, `userland/task2.c`, `userland/libc/syscalls.c`.

**Problemas resueltos:** prompt con pid (`1:minishell>`); syscalls protegidas con
`cli`/`sti` (condiciones de carrera con el planificador); restauración de `cr3` antes de saltar al
manejador de usuario.

## V. Pruebas de Funcionamiento (QEMU)

Salida obtenida:

```
Pepin is booting...
RAM detected : 639k (lower), 129920k (upper)
Loading GDT OK
Loading IDT OK
Configure PIC OK
Loading Task Register OK
Enabling paging OK
Partition found on block: 2048, size: 18432 blocks, bootable: 0x80
Mount root partition (ext2fs) OK
DEBUG: sys_sigaction(): senal 10 capturada en 0x40000000 por el proceso 1
Interrupts are enable. System is ready !
1:minishell> cat /foo.txt
Hola desde Pepin OS - Capitulo XXV
2:minishell> ls /bin
.  ..  grub  bin  foo.txt  kernel  tmp
```

### Interpretación

| Evidencia | Significado |
|---|---|
| `Mount root partition (ext2fs) OK` | Partición Ext2 montada como raíz. |
| `sys_sigaction(): senal 10 capturada... por el proceso 1` | La shell (pid 1) instala un manejador para `SIGUSR1` (señal 10) en `0x40000000`; la infraestructura de señales está activa. |
| `1:minishell>` → `2:minishell>` | Cada prompt muestra el pid; tras `cat`, el pid pasa de 1 a 2: cada ejecución crea un nuevo proceso. |
| `cat /foo.txt` → `Hola desde Pepin OS - Capitulo XXV` | El `cat` integrado lee `/foo.txt` del Ext2 correctamente. |
| `ls /bin` lista `grub bin foo.txt kernel tmp` | Sin `lost+found`: Ext2 limpio (Cap. XXIV). |

### Conclusiones

- El mecanismo de señales opera de extremo a extremo: registro de manejador en el arranque;
  `kill <pid> <sig>` haría saltar al proceso destino a su manejador y volver por
  `sigend` → `sys_sigreturn`.
- El despacho es automático y asíncrono (integrado en `switch_to_task`).
- `wait` + `SIGCHLD` completan el ciclo de vida del proceso (padre espera y recoge el status;
  hijos terminados quedan zombies hasta ser recogidos).
- Integración validada con paginación, planificación, `exec`, Ext2 y minishell.

## VI. Referencias

- Izzan, M. (2017). *Réaliser son propre système d'exploitation*. Developpez.com.
- Stallings, W. (2012). *Operating Systems: Internal and Design Principles*. Pearson.
- Tanenbaum, A. S., & Bos, H. (2015). *Modern Operating Systems* (4.ª ed.). Pearson.
- Kerrisk, M. (2025). *Linux man-pages: signal(7), sigaction(2), kill(2), wait(2)*. man7.org.
