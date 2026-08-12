# Capítulo V: Integración de C y Control de Pantalla

En este capítulo, el kernel deja de ser solo ensamblador para integrar código en lenguaje C. También se implementa un controlador de pantalla más avanzado.

## Objetivos
- Configurar un entorno de compilación híbrido (ASM + C).
- Implementar funciones básicas de manejo de pantalla en C (`putcar`, `print`, `scrollup`).
- Gestionar los atributos de color y el desplazamiento (scrolling) de la pantalla.

## Archivos
- `bootsect.asm`: Igual que en el capítulo anterior, prepara el modo protegido.
- `kernel.asm`: Ahora sirve como trampolín (trampoline) para llamar a la función `_start` de C.
- `kernel.c`: Lógica principal del kernel escrita en C.
- `screen.c`: Controlador de pantalla VGA en modo texto.
- `types.h`: Definiciones de tipos de datos comunes.
- `Makefile`: Gestiona la compilación de objetos `.o` y el enlazado final.

## Personalización
En `screen.c`, puedes cambiar el color por defecto de la consola:
```c
char kattr = 0x0E; /* Cambia este valor por otro atributo VGA */
```
Y en `kernel.c` puedes ver cómo se cambia dinámicamente:
```c
kattr = 0x5E;
print("Mensaje en color\n");
```
