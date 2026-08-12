# Capítulo III: Carga del Núcleo (Kernel)

En este capítulo, el sector de arranque se encarga de cargar un segundo binario (el kernel) desde el disquete a la memoria.

## Objetivos
- Usar la interrupción `0x13` del BIOS para leer sectores del disco.
- Cargar el kernel en la dirección `0x1000` (segmento `0x100`).
- Saltar a la ejecución del kernel cargado.

## Archivos
- `bootsect.asm`: Sector de arranque que carga el kernel.
- `kernel.asm`: Un kernel simple que imprime un mensaje.
- `UTIL.INC`: Funciones de utilidad compartidas (como `afficher`).
- `Makefile`: Automatización de la compilación y creación de la imagen.

## Personalización
Puedes cambiar el mensaje que muestra el kernel en `kernel.asm`:
```assembly
msg00: db '¡Hola desde el Kernel!', 10, 0
```
Y los colores en `UTIL.INC` como se explicó en el capítulo anterior.
