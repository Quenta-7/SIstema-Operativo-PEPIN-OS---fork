# Capítulo II: El Sector de Arranque (Bootsector)

En este capítulo se introduce la creación de un sector de arranque (bootsector) básico que se carga en la dirección de memoria `0x7C00`.

## Objetivos
- Configurar los registros de segmento.
- Implementar una rutina de impresión simple utilizando la interrupción `0x10` del BIOS.
- Mostrar el mensaje "Hello World !".

## Archivos
- `bootsect.asm`: Código fuente en ensamblador NASM.
- `bootsect`: Binario generado de 512 bytes.
- `floppyA`: Imagen de disco flexible que contiene el bootsector.

## Personalización
En el archivo `bootsect.asm`, puedes cambiar el color del texto modificando el valor del registro `bx` en la rutina `afficher`:
```assembly
mov bx, 0x07  ; Cambia el 0x07 por otro atributo de color BIOS
```
