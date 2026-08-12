# Capítulo IX: Entrada de Usuario y Teclado

En el capítulo final de esta serie, el kernel se vuelve interactivo al procesar las señales enviadas por el teclado.

## Objetivos
- Leer scancodes desde el puerto `0x60`.
- Implementar un mapa de teclado (`kbdmap`) para traducir scancodes a caracteres ASCII.
- Gestionar teclas especiales como Shift, Ctrl y Alt.
- Mostrar los caracteres en pantalla a medida que el usuario escribe.

## Archivos
- `kern/kbd.h`: Contiene el mapa de teclado (layout) para traducir las teclas.
- `kern/io.h`: Definiciones de funciones para leer/escribir en puertos de E/S (`inb`, `outb`).
- `kern/interrupt.c`: Actualizado para procesar los scancodes del teclado y manejar el estado de las teclas modificadoras.

## Personalización
En `interrupt.c`, puedes ver cómo se manejan los scancodes. Si quieres cambiar la disposición del teclado (por ejemplo, de QWERTY a AZERTY), deberías modificar el array `kbdmap` en `kbd.h`.

También puedes añadir un cursor visual en `screen.c` para indicar dónde se escribirá el siguiente carácter.
