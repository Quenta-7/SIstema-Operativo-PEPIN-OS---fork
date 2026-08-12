# Capítulo VIII: Gestión de Interrupciones

En este capítulo, el kernel aprende a responder a eventos externos, como el reloj del sistema o las pulsaciones del teclado, mediante interrupciones.

## Objetivos
- Configurar la IDT (Interrupt Descriptor Table).
- Programar el PIC (Programmable Interrupt Controller) para mapear las interrupciones de hardware.
- Implementar manejadores de interrupción (ISR - Interrupt Service Routines) en C.
- Habilitar las interrupciones mediante la instrucción `sti`.

## Archivos
- `kern/idt.c`: Configuración de la tabla de descriptores de interrupción.
- `kern/pic.c`: Inicialización y configuración del controlador de interrupciones (8259A).
- `kern/interrupt.c`: Contiene los manejadores (ISR) para el reloj y el teclado.
- `kern/int.asm`: Código en ensamblador necesario para salvar el estado de los registros antes de llamar a las funciones en C.

## Personalización
En `interrupt.c`, puedes cambiar lo que sucede cuando ocurre una interrupción. Por ejemplo, podrías cambiar el color de la pantalla cada vez que se pulsa una tecla:
```c
void isr_kbd_int(void)
{
	kattr++; /* Cambia el color */
	print("teclado\n");
}
```
