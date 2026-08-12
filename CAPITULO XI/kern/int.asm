; ============================================================
; int.asm — Stubs de interrupción en ensamblador (Capítulo XI)
; ============================================================

; Importa los manejadores de interrupción definidos en C
extern isr_default_int, isr_GP_exc, isr_clock_int, isr_kbd_int, do_syscalls
; Exporta los símbolos de stubs para que puedan ser referenciados en idt.c
global _asm_default_int, _asm_exc_GP, _asm_irq_0, _asm_irq_1, _asm_syscalls

; ============================================================
; Macro SAVE_REGS:
; Salva el estado completo del procesador (registros generales y de segmento)
; en la pila al ocurrir una interrupción y configura DS con el selector de
; datos del kernel (0x10) para el correcto funcionamiento del código C.
; ============================================================
%macro	SAVE_REGS 0
	pushad         ; Salva todos los registros de propósito general (EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI)
	push ds        ; Salva el segmento de datos actual
	push es        ; Salva el segmento extra actual
	push fs        ; Salva el segmento FS actual
	push gs        ; Salva el segmento GS actual
	push ebx       ; Salva EBX temporalmente para usarlo como registro de trabajo
	mov bx,0x10    ; Carga el descriptor de datos de kernel (0x10) en BX
	mov ds,bx      ; Establece DS al segmento de datos del kernel
	pop ebx        ; Restaura EBX
%endmacro

; ============================================================
; Macro RESTORE_REGS:
; Restaura los registros de segmento y de propósito general en el orden
; inverso al que fueron guardados por SAVE_REGS.
; ============================================================
%macro	RESTORE_REGS 0
	pop gs         ; Restaura GS
	pop fs         ; Restaura FS
	pop es         ; Restaura ES
	pop ds         ; Restaura DS
	popad          ; Restaura todos los registros de propósito general
%endmacro

; Stub para interrupciones por defecto no configuradas
_asm_default_int:
	SAVE_REGS              ; Salva estado
	call isr_default_int   ; Llama al manejador en C
	mov al,0x20            ; Envía señal de fin de interrupción (EOI) al PIC
	out 0x20,al            ; Envía EOI al puerto 0x20
	RESTORE_REGS           ; Restaura estado
	iret                   ; Retorna de la interrupción

; Stub para la excepción #GP (Fallo de Protección General)
_asm_exc_GP:
	SAVE_REGS              ; Salva estado
	call isr_GP_exc        ; Llama al manejador C de GP (detiene el sistema)
	RESTORE_REGS           ; Restaura estado (nunca ejecutado)
	add esp,4              ; Limpia el código de error empujado por el CPU en la pila
	iret                   ; Retorna de la interrupción

; Stub para IRQ 0 (Reloj del sistema)
_asm_irq_0:
	SAVE_REGS              ; Salva estado
	call isr_clock_int     ; Llama al manejador del timer en C
	mov al,0x20            ; Envía EOI al PIC maestro
	out 0x20,al            ; Envía EOI
	RESTORE_REGS           ; Restaura estado
	iret                   ; Retorna

; Stub para IRQ 1 (Teclado)
_asm_irq_1:
	SAVE_REGS              ; Salva estado
	call isr_kbd_int       ; Llama al manejador del teclado en C
	mov al,0x20            ; Envía EOI al PIC maestro
	out 0x20,al            ; Envía EOI
	RESTORE_REGS           ; Restaura estado
	iret                   ; Retorna

; Stub de llamadas al sistema (Syscalls, int 0x30)
_asm_syscalls:
	SAVE_REGS              ; Salva estado
	push eax                 ; transmission du numero d'appel — Pasa el número de syscall como parámetro (guardado en EAX)
	call do_syscalls         ; Llama a la función de syscalls en C
	pop eax                  ; Limpia el parámetro de la pila
	RESTORE_REGS           ; Restaura estado
	iret                   ; Retorna al proceso de usuario


