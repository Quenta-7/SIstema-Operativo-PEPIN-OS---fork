; int.asm — envolturas en ensamblador de interrupciones/excepciones.
; La CPU salta aquí cuando dispara una interrupción/excepción. Guardan el
; contexto, envían al C a que lo procese, y restauran todo. Están "enganchadas"
; en la IDT (ver idt.c).

; Funciones C a las que se delega la atención...
extern isr_default_int, isr_GP_exc, isr_PF_exc, isr_clock_int, isr_kbd_int, do_syscalls
; ...y etiquetas que la IDT referencia como manejadores.
global _asm_default_int, _asm_exc_GP, _asm_exc_PF, _asm_irq_0, _asm_irq_1, _asm_syscalls

; Guarda TODOS los registros del procesador (contexto del cambio de modo).
%macro	SAVE_REGS 0
	pushad  		; todos los registros de propósito general.
	push ds			; y los selectores de segmento de datos (privilegio del kernel).
	push es
	push fs
	push gs 
	push ebx		; guarda ebx para poder usarlo como máscara...
	mov bx,0x10		; cargamos el selector del segmento de datos del núcleo (0x10).
	mov ds,bx		; ...para que toda lectura/escritura vaya al modo kernel.
	pop ebx			; restauramos ebx original.
%endmacro

; Operación inversa: restaura TODOS los registros.
%macro	RESTORE_REGS 0
	pop gs
	pop fs
	pop es
	pop ds
	popad
%endmacro

; --- Interrupción genérica: avisar al C, rearmar el PIC y regresar.
_asm_default_int:
	SAVE_REGS
	call isr_default_int		; avisa (directo a C).
	mov al,0x20			; EOI (fin de interrupción) al PIC:
	out 0x20,al			; envía 0x20 al puerto maestro para rearmarlo.
	RESTORE_REGS
	iret				; retorno de interrupción (restaura el contexto de usuario).

; --- Excepciones con código de error (#GP y #PF): la CPU empuja uno de esos
; códigos en la pila; por eso, tras restaurar, hay que descartarlo con add esp,4.
_asm_exc_GP:
	SAVE_REGS
	call isr_GP_exc			; llama al manejador en C.
	RESTORE_REGS
	add esp,4			; descarga el código de error empujado por la CPU.
	iret

_asm_exc_PF:			; Page Fault (fallo de página).
	SAVE_REGS
	call isr_PF_exc			; llama al manejador en C (demand paging...).
	RESTORE_REGS
	add esp,4			; retira el código de error de la pila.
	iret

; --- IRQ0 (reloj): manejar, rearmar PIC maestro.
_asm_irq_0:
	SAVE_REGS
	call isr_clock_int		; scheduler en C.
	mov al,0x20
	out 0x20,al			; EOI al PIC.
	RESTORE_REGS
	iret

; --- IRQ1 (teclado).
_asm_irq_1:
	SAVE_REGS
	call isr_kbd_int		; lee y traduce el teclado en C.
	mov al,0x20
	out 0x20,al			; EOI al PIC.
	RESTORE_REGS
	iret

; --- Interrupciones "syscalls": el número de llamada se pasa en eax.
_asm_syscalls:
	SAVE_REGS
	push eax			; pasamos a C el número de llamada que el proceso deja en eax.
	call do_syscalls					; lo procesa en C (syscalls.c).
	pop eax							; recogemos el resultado devuelto.
	RESTORE_REGS
	iret