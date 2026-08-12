# Capítulo IV: El Modo Protegido

Este capítulo marca un hito importante: el paso de 16 bits (Modo Real) a 32 bits (Modo Protegido).

## Objetivos
- Definir una GDT (Global Descriptor Table) básica.
- Cargar la GDT usando la instrucción `lgdt`.
- Activar el bit de protección en el registro `CR0`.
- Realizar un salto largo para actualizar el selector de código y entrar en modo de 32 bits.
- Escribir directamente en la memoria de video VGA (`0xB8000`) desde el kernel de 32 bits.

## Archivos
- `bootsect.asm`: Realiza el cambio a Modo Protegido y carga el kernel.
- `kernel.asm`: Código de 32 bits que interactúa con la memoria VGA.
- `UTIL.INC`: Funciones de utilidad (solo usadas en la fase de 16 bits).
- `Makefile`: Automatización de la compilación.

## Personalización
En `kernel.asm`, ahora puedes escribir en cualquier parte de la pantalla modificando las direcciones de memoria:
```assembly
mov byte [0xB8000], 'A'  ; Escribe 'A' en la primera posición (esquina superior izquierda)
mov byte [0xB8001], 0x0F ; Atributo: Blanco sobre negro
```
Recuerda que cada carácter usa 2 bytes (ASCII y Atributo).
