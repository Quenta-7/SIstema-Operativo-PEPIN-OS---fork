# Dónde está cada cosa en el Capítulo XXV

Resumen para cuando el profe pregunte "¿y dónde está eso?".

## Mapa general

| Qué es | Código / origen | Dónde vive | Evidencia en el arranque |
|---|---|---|---|
| Kernel (con señales) | `kern/*` (process.c, schedule.c, syscalls.c, signal.c, signal.h, syscalls.h, kernel.c) | `kern/kernel` | lo carga QEMU: `make run` |
| Minishell | `userland/shell.c` | compila a **`/bin/sh`** en el disco | prompt `minishell>` |
| `cat` (integrado) | `userland/shell.c` (comando `cat`) | en la propia shell | `cat /foo.txt` imprime |
| `kill` | `userland/kill.c` | `userland/kill` → **`/bin/kill`** | binario ELF para enviar señales |
| Demo de señales (emisor/receptor) | `userland/task1.c`, `userland/task2.c` | **`/bin/task1`**, **`/bin/task2`** | ver demo abajo |
| `sigaction`/`wait` | kern | casos 11-14 de `switch` en `syscalls.c` | `DEBUG: sys_sigaction(): signal 10 trapped at 0x40000000 by process 1` |
| `foo.txt` | grabado en la partición ext2 de `disk.img` | raíz `/foo.txt` | `cat /foo.txt` → "Hola desde Pepin OS - Capitulo XXV" |
| Carpetas `grub`, `kernel`, `bin`, `tmp` | sistema de archivos ext2 | dentro de `disk.img` | `ls` en el minishell |
| La imagen de disco | ensamblada desde `part.img` + MBR | `disk.img` (10 MB) + `part.img` (partición) | `Partition found... Mount root partition... OK` |

## Punto clave sobre las señales

El capítulo XXV = **capítulo XXIV + las cuatro syscalls de señales y wait**:
- Syscalls 11-14 en `kern/syscalls.c`: `sys_wait`, `sys_kill` (con `cli`/`sti`), `sys_sigaction`, `sys_sigreturn`.
- Estructuras en `kern/process.h`: campos `parent`, `child`, `sibling`, `signal`, `sigfn[32]`, `status`, `state`.
- Encolado/despacho en `kern/schedule.c` (`header_signal` + `handle_signal` en `switch_to_task`) y `kern/signal.c`.

Están combinadas **sobre la base del capítulo XXIV que ya funciona** (minishell con `cat` integrado, disco ext2 sin `lost+found`). En el arranque se ve la infra activa:

```
DEBUG: sys_sigaction(): signal 10 trapped at 0x40000000 by process 1
```

## Comando para ejecutar el capítulo (1 comando)

En la raíz del capítulo:

```bash
make run
```

Arranca QEMU con `kern/kernel` + `disk.img`. En la shell `minishell>` puedes probar:

```
cat /foo.txt
ls /bin
cd /bin
ls
```

## Demo de señales

Hay dos binarios en `/bin` pensados para ello:

- `task1` → hace `exec task2` y registra un `sigaction`.
- `task2` → proceso esperando/receptor.
- `kill <pid> <sig> ...` → envía la señal.

Ejemplo típico (desde la shell, tras `make run`):

```
cd /bin
```
(necesario: el `exec` del shell resuelve rutas relativas al directorio de trabajo)

```
task1
```
(arranca `task1`, que a su vez hace `exec task2` — `task2` instala su `sigaction` y queda esperando señales; verás el `DEBUG: sys_sigaction()`)

```
kill <pid-de-task1> 10
```
(manda la señal 10, la misma que el `sys_sigaction` captura en el arranque)

> Nota: los `pid` los ve en el prompt de la shell (`1:minishell>`, `2:minishell>`, ...). Ajusta el `pid` y el `sig` según lo que quieras probar.

## Cómo inspeccionar el disco (contestación tipo)

`/foo.txt` y los binarios **no están como archivos sueltos** en la carpeta del capítulo:
están dentro de la partición ext2 de `disk.img` (que empieza en el sector 2048). Se inspeccionan con `debugfs` sobre `part.img`:

```bash
debugfs -R "ls -l /"       part.img   # ver raíz: grub kernel bin tmp cat foo.txt
debugfs -R "ls -l /bin"    part.img   # ver sh, cat, kill, task1, task2
debugfs -R "cat /foo.txt"  part.img   # "Hola desde Pepin OS - Capitulo XXV"
```