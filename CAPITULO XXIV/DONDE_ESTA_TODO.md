# Dónde está cada cosa en el Capítulo XXIV

Resumen para cuando el profe pregunte "¿y dónde está eso?".

## Mapa general

| Qué es | Código / origen | Dónde vive | Evidencia en el arranque |
|---|---|---|---|
| Kernel | `kern/*` (elf.c, syscalls, interrupt, process...) | `kern/kernel` | lo carga QEMU: `make run` |
| La minishell | `userland/shell.c` | compila a **`/bin/sh`** en el disco | prompt `minishell>` |
| `cat` (integrado) | `userland/shell.c` (omand `cat`) | en la propia shell | `cat /foo.txt` imprime |
| `cat` (binario) | `userland/cat.c` | `userland/cat` → **`/bin/cat`** y **`/cat`** | ejecutable ELF |
| `foo.txt` | **no es un `.txt` suelto** | grabado en la partición ext2 de `disk.img` (raíz `/foo.txt`) | `cat /foo.txt` → "Hola desde Pepin OS - Capitulo XXIV" |
| Carpetas `grub`, `kernel`, `bin`, `tmp` | al sistema de archivos ext2 | dentro de `disk.img` | `ls` en el minishell |
| La imagen de disco | None (se puede ver / montar) | `disk.img` (10 MB) + `part.img` (partición) | `Partition found... Mount root partition... OK` |

## Punto clave para explicar

`foo.txt` **NO es un archivo suelto en la carpeta del capítulo** (no verás un `foo.txt` junto a `shell.c`).
Está **grabado dentro del sistema de archivos ext2 de `disk.img`**, en su raíz `/`.
Por eso:
- con el minisell `ls /` se listan las carpetas y `foo.txt`;
- con `cat /foo.txt` se imprime su contenido.

Si el profe pregunta cómo se crea / dónde está:
- El disco es `disk.img` (MBR) con la partición `part.img` en el sector 2048.
- La partición es ext2. Se inspecciona con `debugfs`:

  ```bash
  debugfs -R "ls -l /"    part.img      # ver la raíz (grub, kernel, bin, tmp, cat, foo.txt)
  debugfs -R "cat /foo.txt" part.img     # ver el contenido
  ```

## Comando para ejecutar el capítulo (1 comando)

En la raíz del capítulo:

```bash
make run
```

Arranca QEMU con `kern/kernel` + `disk.img`. En la shell `minishell>` puedes probar:
```
cat /foo.txt
ls
cd /bin
ls
```

## Nota

En el tutorial original las carpetas `grub/kernel/bin/tmp` y `foo.txt` **ya venían metidas dentro de la imagen** (no como archivos sueltos). Aquí se reconstruyeron igual para que el `ls` salga tal cual.