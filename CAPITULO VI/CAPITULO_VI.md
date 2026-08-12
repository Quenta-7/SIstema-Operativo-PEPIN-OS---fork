# Capítulo VI: Organización del Código y Biblioteca Básica

A medida que el kernel crece, es necesario organizar mejor los archivos y crear una pequeña biblioteca de funciones útiles.

## Objetivos
- Separar el código de arranque (`boot`) del código del núcleo (`kern`).
- Implementar una biblioteca básica (`lib.c`, `lib.h`) con funciones comunes como `memcpy`, `memset`, etc.
- Mejorar el controlador de pantalla separando la interfaz (`screen.h`) de la implementación (`screen.c`).
- Definir estructuras de datos para la GDT en C.

## Archivos
- `boot/`: Contiene el sector de arranque y archivos relacionados.
- `kern/`: Contiene el código fuente del núcleo.
    - `kernel.c`: Punto de entrada del kernel.
    - `gdt.c`: Configuración de la GDT desde C.
    - `lib.c`: Biblioteca de funciones auxiliares.
    - `screen.c`: Controlador de pantalla mejorado.
- `Makefile`: Ahora gestiona la compilación recursiva en ambos directorios.

## Personalización
Puedes añadir tus propias funciones a `lib.c` para facilitar el desarrollo, como funciones para manipular cadenas de texto o trabajar con memoria.
El color de la pantalla ahora se define inicialmente en `screen.h`:
```c
char kattr = 0x07; /* Gris sobre negro por defecto */
```
