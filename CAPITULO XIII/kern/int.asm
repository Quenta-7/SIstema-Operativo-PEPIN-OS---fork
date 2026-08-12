; int.asm - Manejadores de interrupción en bajo nivel (Ensamblador)
; Capítulo XIII - Configura llamadas a C y salvaguarda el estado del procesador

; Referencias a las funciones de manejo escritas en C (interrupt.c y syscalls.c)
extern isr_default_int, isr_GP_exc, isr_PF_exc, isr_clock_int, isr_kbd_int, do_syscalls
; Exporta los stubs para que puedan ser referenciados e instalados en la IDT (idt.c)
global _asm_default_int, _asm_exc_GP, _asm_exc_PF, _asm_irq_0, _asm_irq_1, _asm_syscalls

; Macro para guardar los registros del procesador y cambiar al contexto del kernel
%macro	SAVE_REGS 0
	pushad      ; Guarda EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI
	push ds     ; Guarda los selectores de segmento de datos
	push es
	push fs
	push gs 
	push ebx    ; Guarda temporalmente EBX
	mov bx,0x10 ; Carga el descriptor de datos del kernel (0x10)
	mov ds,bx   ; Establece el segmento de datos del kernel para las rutinas de C
	pop ebx     ; Restaura EBX
%endmacro

; Macro para restaurar los registros del procesador a su estado previo a la interrupción
%macro	RESTORE_REGS 0
	pop gs      ; Restaura los selectores de segmento
	pop fs
	pop es
	pop ds
	popad       ; Restaura EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI
%endmacro

; Stub genérico para interrupciones
_asm_default_int:
	SAVE_REGS
	call isr_default_int
	mov al,0x20
	out 0x20,al ; Envía EOI (End of Interrupt) al PIC Master
	RESTORE_REGS
	iret        ; Retorno de interrupción

; Stub para la excepción General Protection Fault #GP
_asm_exc_GP:
	SAVE_REGS
	call isr_GP_exc
	RESTORE_REGS
	add esp,4   ; Limpia el código de error empujado por la CPU en la pila
	iret

; Stub para la excepción Page Fault #PF
_asm_exc_PF:
	SAVE_REGS
	call isr_PF_exc
	RESTORE_REGS
	add esp,4   ; Limpia el código de error de la pila
	iret

; Stub para la interrupción de Reloj (IRQ 0)
_asm_irq_0:
	SAVE_REGS
	call isr_clock_int
	mov al,0x20
	out 0x20,al ; EOI al PIC Master
	RESTORE_REGS
	iret

; Stub para la interrupción del Teclado (IRQ 1)
_asm_irq_1:
	SAVE_REGS
	call isr_kbd_int
	mov al,0x20
	out 0x20,al ; EOI al PIC Master
	RESTORE_REGS
	iret

; Stub de llamadas al sistema (Syscalls, int 0x30)
_asm_syscalls:
	SAVE_REGS
	push eax                 ; Envía el número de llamada al sistema (EAX) como argumento
	call do_syscalls
	pop eax                  ; Limpia el argumento del stack
	RESTORE_REGS
	iret
