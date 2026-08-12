; int.asm - Manejadores de interrupción de bajo nivel (Assembly)
; Capítulo XV - PEPIN OS

; Funciones externas en C para manejar interrupciones
extern isr_default_int, isr_GP_exc, isr_PF_exc, isr_clock_int, isr_kbd_int, do_syscalls

; Stubs de bajo nivel exportados para instalar en la IDT
global _asm_default_int, _asm_exc_GP, _asm_exc_PF, _asm_irq_0, _asm_irq_1, _asm_syscalls

; Macro para guardar los registros y configurar el selector de datos del kernel
%macro	SAVE_REGS 0
	pushad      ; Guarda EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI
	push ds     ; Guarda los selectores de segmento previos
	push es
	push fs
	push gs 
	push ebx    ; Guardar EBX temporalmente
	mov bx,0x10 ; Selector de datos del kernel (0x10)
	mov ds,bx   ; Configurar DS con datos del kernel
	pop ebx     ; Restaurar EBX
%endmacro

; Macro para restaurar el estado de los registros previo a la interrupción
%macro	RESTORE_REGS 0
	pop gs      ; Restaurar selectores de segmento
	pop fs
	pop es
	pop ds
	popad       ; Restaurar registros generales
%endmacro

; Stub genérico para interrupciones por defecto
_asm_default_int:
	SAVE_REGS
	call isr_default_int
	mov al,0x20
	out 0x20,al ; Enviar EOI (End of Interrupt) al PIC maestro
	RESTORE_REGS
	iret

; Stub para excepción General Protection Fault (#GP)
_asm_exc_GP:
	SAVE_REGS
	call isr_GP_exc
	RESTORE_REGS
	add esp,4   ; Limpiar el código de error empujado por la CPU
	iret

; Stub para excepción Page Fault (#PF)
_asm_exc_PF:
	SAVE_REGS
	call isr_PF_exc
	RESTORE_REGS
	add esp,4   ; Limpiar el código de error empujado por la CPU
	iret

; Stub para interrupción de Reloj (IRQ 0)
_asm_irq_0:
	SAVE_REGS
	call isr_clock_int
	mov al,0x20
	out 0x20,al ; Enviar EOI al PIC maestro
	RESTORE_REGS
	iret

; Stub para interrupción de Teclado (IRQ 1)
_asm_irq_1:
	SAVE_REGS
	call isr_kbd_int
	mov al,0x20
	out 0x20,al ; Enviar EOI al PIC maestro
	RESTORE_REGS
	iret

; Stub para llamadas al sistema (int 0x30)
_asm_syscalls:
	SAVE_REGS
	push eax                 ; Pasar el número de syscall (EAX) como argumento
	call do_syscalls
	pop eax                  ; Limpiar el argumento de la pila
	RESTORE_REGS
	iret
