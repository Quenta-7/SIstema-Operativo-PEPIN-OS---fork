; ==============================================================================
; Sistema Operativo Pepin - Capítulo XIX
; Archivo: kern/int.asm
; Descripción: Envoltorios (wrappers) en ensamblador de bajo nivel para los
;              manejadores de interrupciones, excepciones (#GP, #PF), del temporizador,
;              teclado y llamadas al sistema (int 0x30).
; ==============================================================================

; Funciones en C invocadas por los manejadores de interrupción
extern isr_default_int, isr_GP_exc, isr_PF_exc, isr_clock_int, isr_kbd_int, do_syscalls

; Simbolos exportados para ser asignados en la IDT
global _asm_default_int, _asm_exc_GP, _asm_exc_PF, _asm_irq_0, _asm_irq_1, _asm_syscalls

; ------------------------------------------------------------------------------
; Macro SAVE_REGS: Guarda el contexto de registros del procesador y conmuta
;                  los segmentos de datos al selector del Kernel (0x10).
; ------------------------------------------------------------------------------
%macro	SAVE_REGS 0
	pushad          ; Guarda EAX, ECX, EDX, EBX, ESP original, EBP, ESI, EDI
	push ds         ; Guarda selector de segmento de datos
	push es         ; Guarda selector de segmento extra
	push fs         ; Guarda selector FS
	push gs         ; Guarda selector GS
	push ebx
	mov bx,0x10     ; Carga selector de segmento de datos del kernel (0x10)
	mov ds,bx
	pop ebx
%endmacro

; ------------------------------------------------------------------------------
; Macro RESTORE_REGS: Restaura el contexto de registros en orden inverso.
; ------------------------------------------------------------------------------
%macro	RESTORE_REGS 0
	pop gs          ; Restaura GS
	pop fs          ; Restaura FS
	pop es          ; Restaura ES
	pop ds          ; Restaura DS
	popad           ; Restaura todos los registros de propósito general
%endmacro

; ------------------------------------------------------------------------------
; Manejador genérico/por defecto de interrupciones no especificadas
; ------------------------------------------------------------------------------
_asm_default_int:
	SAVE_REGS
	call isr_default_int
	mov al,0x20     ; Enviar EOI (End of Interrupt) al PIC maestro
	out 0x20,al
	RESTORE_REGS
	iret            ; Retornar de la interrupción

; ------------------------------------------------------------------------------
; Manejador de la excepción de Falla de Protección General (#GP - Excepción 13)
; ------------------------------------------------------------------------------
_asm_exc_GP:
	SAVE_REGS
	call isr_GP_exc
	RESTORE_REGS
	add esp,4       ; Descartar el código de error empilado por la CPU
	iret

; ------------------------------------------------------------------------------
; Manejador de la excepción de Falla de Página (#PF - Excepción 14)
; ------------------------------------------------------------------------------
_asm_exc_PF:
	SAVE_REGS
	call isr_PF_exc
	RESTORE_REGS
	add esp,4       ; Descartar el código de error empilado por la CPU
	iret

; ------------------------------------------------------------------------------
; Manejador de la interrupción del reloj del sistema (IRQ0 -> Vector 32)
; ------------------------------------------------------------------------------
_asm_irq_0:
	SAVE_REGS
	call isr_clock_int
	mov al,0x20     ; Enviar EOI (End of Interrupt) al PIC
	out 0x20,al
	RESTORE_REGS
	iret

; ------------------------------------------------------------------------------
; Manejador de la interrupción del teclado PS/2 (IRQ1 -> Vector 33)
; ------------------------------------------------------------------------------
_asm_irq_1:
	SAVE_REGS
	call isr_kbd_int
	mov al,0x20     ; Enviar EOI (End of Interrupt) al PIC
	out 0x20,al
	RESTORE_REGS
	iret

; ------------------------------------------------------------------------------
; Manejador de las llamadas al sistema (Syscalls - int 0x30 -> Vector 48)
; ------------------------------------------------------------------------------
_asm_syscalls:
	SAVE_REGS
	push eax        ; Transmitir el número de llamada al sistema (EAX) como parámetro C
	call do_syscalls
	pop eax         ; Limpiar el argumento empilado
	RESTORE_REGS
	iret            ; Retornar al proceso de usuario
